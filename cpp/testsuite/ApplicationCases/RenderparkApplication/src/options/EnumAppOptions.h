#ifndef __ENUM_APP_OPTIONS__
#define __ENUM_APP_OPTIONS__

class EnumAppOptions {
  public:
    EnumAppOptions(int inWidth, int inHeight, int inNqcdivs);

    int width;
    int height;
    int nqcdivs;
    int yesValue;
    int noValue;
    int debug;
};

inline
EnumAppOptions::EnumAppOptions(int inWidth, int inHeight, int inNqcdivs) : width(inWidth), height(inHeight), nqcdivs(inNqcdivs), yesValue(1), noValue(0), debug(0) {
}

#endif
