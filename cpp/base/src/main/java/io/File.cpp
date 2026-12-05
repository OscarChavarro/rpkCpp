#include <cerrno>
#include <cstdio>
#include <cstring>

#include "java/io/File.h"
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include "java/nio/file/Path.h"
#include "java/util/ArrayList.txx"
namespace java {

bool
File::isValidPath(const char *rawPath) {
    return rawPath != nullptr && rawPath[0] != '\0';
}

bool
File::canOpenWithMode(const char *rawPath, const char *mode, int *errorCode) {
    errno = 0;
    FILE *probe = std::fopen(rawPath, mode);
    if ( probe == nullptr ) {
        if ( errorCode != nullptr ) {
            *errorCode = errno;
        }
        return false;
    }
    std::fclose(probe);
    if ( errorCode != nullptr ) {
        *errorCode = 0;
    }
    return true;
}

bool
File::isDirectoryByReadProbe(const char *rawPath) {
    int openError = 0;
    if ( canOpenWithMode(rawPath, "rb", &openError) ) {
        errno = 0;
        FILE *probe = std::fopen(rawPath, "rb");
        if ( probe == nullptr ) {
            return false;
        }
        unsigned char byteProbe = 0;
        errno = 0;
        const std::size_t readCount = std::fread(&byteProbe, 1, 1, probe);
        const bool isDirectory = (readCount == 0) && (std::ferror(probe) != 0) && (errno == EISDIR);
        std::fclose(probe);
        return isDirectory;
    }

    if ( openError == EISDIR ) {
        return true;
    }

    const std::size_t pathLength = std::strlen(rawPath);
    char *slashPath = new char[pathLength + 2];
    std::memcpy(slashPath, rawPath, pathLength);
    slashPath[pathLength] = '/';
    slashPath[pathLength + 1] = '\0';

    int slashError = 0;
    const bool slashOpenOk = canOpenWithMode(slashPath, "rb", &slashError);
    delete[] slashPath;
    if ( slashOpenOk ) {
        return true;
    }
    return slashError == EISDIR || slashError == EACCES || slashError == EPERM;
}

File::File(const char *path):
    path(path)
{
}

File::File(const java::String &path):
    path(path)
{
}

File::~File() {
    dispose();
}

void
File::dispose() {
    path.dispose();
}

java::String
File::getPath() const {
    return path;
}

java::String
File::getAbsolutePath() const {
    if ( path.length() > 0 && path.charAt(0) == '/' ) {
        return path;
    }
    char buffer[4096];
    if ( getcwd(buffer, sizeof(buffer)) == nullptr ) {
        return path;
    }
    java::String cwd(buffer);
    if ( path.length() == 0 ) {
        return cwd;
    }
    return cwd + "/" + path;
}

java::String
File::getName() const {
    const int separator = path.indexOf('/');
    if ( separator < 0 ) {
        return path;
    }
    int tailStart = separator + 1;
    int lastSeparator = separator;
    while ( true ) {
        const int nextSeparator = path.indexOf('/', tailStart);
        if ( nextSeparator < 0 ) {
            break;
        }
        lastSeparator = nextSeparator;
        tailStart = nextSeparator + 1;
    }
    return path.substring(lastSeparator + 1);
}

bool
File::exists() const {
    const char *rawPath = path.c_str();
    if ( !isValidPath(rawPath) ) {
        return false;
    }

    int readError = 0;
    if ( canOpenWithMode(rawPath, "rb", &readError) ) {
        return true;
    }
    if ( readError == EACCES || readError == EPERM || readError == EISDIR ) {
        return true;
    }
    return isDirectoryByReadProbe(rawPath);
}

bool
File::isDirectory() const {
    const char *rawPath = path.c_str();
    if ( !isValidPath(rawPath) ) {
        return false;
    }

    return isDirectoryByReadProbe(rawPath);
}

bool
File::isFile() const {
    if ( !exists() ) {
        return false;
    }
    return !isDirectory();
}

bool
File::canRead() const {
    const char *rawPath = path.c_str();
    if ( !isValidPath(rawPath) ) {
        return false;
    }
    // As Java, the permission of the file or the directory, which must exist
    return access(rawPath, R_OK) == 0;
}

bool
File::canWrite() const {
    const char *rawPath = path.c_str();
    if ( !isValidPath(rawPath) ) {
        return false;
    }
    // As Java, the permission of the file or the directory, which must
    // exist. Opening it to append would create it, and fails on a directory
    return access(rawPath, W_OK) == 0;
}

bool
File::mkdirs() const {
    const char *rawPath = path.c_str();
    if ( !isValidPath(rawPath) ) {
        return false;
    }

    if ( isDirectoryByReadProbe(rawPath) ) {
        return true;
    }

    const std::size_t len = std::strlen(rawPath);
    char *tmp = new char[len + 1];
    std::memcpy(tmp, rawPath, len + 1);

    for ( std::size_t i = 1; i < len; i++ ) {
        if ( tmp[i] == '/' ) {
            tmp[i] = '\0';
            mkdir(tmp, 0775);
            tmp[i] = '/';
        }
    }

    errno = 0;
    const bool created = (mkdir(tmp, 0775) == 0);
    delete[] tmp;

    return created || isDirectoryByReadProbe(rawPath);
}

bool
File::renameTo(const File &dest) const {
    const java::String from = toPath().toString();
    const java::String to = dest.toPath().toString();
    return std::rename(from.c_str(), to.c_str()) == 0;
}

java::Path
File::toPath() const {
    return Path::of(path);
}

java::ArrayList<java::String>
File::list() const {
    java::ArrayList<java::String> names;
    const char *rawPath = path.c_str();
    if ( !isValidPath(rawPath) ) {
        return names;
    }
    DIR *dir = opendir(rawPath);
    if ( dir == nullptr ) {
        return names;
    }
    struct dirent *entry;
    while ( (entry = readdir(dir)) != nullptr ) {
        if ( std::strcmp(entry->d_name, ".") == 0 || std::strcmp(entry->d_name, "..") == 0 ) {
            continue;
        }
        names.add(java::String(entry->d_name));
    }
    closedir(dir);
    return names;
}

java::ArrayList<java::File*>
File::listFiles() const {
    java::ArrayList<java::File*> files;
    java::ArrayList<java::String> names = list();
    const java::String base = path;
    const bool needsSlash = base.length() > 0 && base.charAt(base.length() - 1) != '/';
    for ( long int i = 0; i < names.size(); i++ ) {
        std::size_t total = std::strlen(base.c_str()) + std::strlen(names.get(i).c_str()) + 2;
        char *full = new char[total];
        std::snprintf(full, total, "%s%s%s", base.c_str(), needsSlash ? "/" : "", names.get(i).c_str());
        files.add(new File(full));
        delete[] full;
    }
    return files;
}

}
