#ifndef __MGF_ERROR__
#define __MGF_ERROR__

/**
The results of reading MGF: OK or an error code, with its message
*/
class MgfError final {
  public:
    enum Code {
    MGF_OK = 0, // normal return value
    MGF_ERROR_UNKNOWN_ENTITY = 1,
    MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS = 2,
    MGF_ERROR_ARGUMENT_TYPE = 3,
    MGF_ERROR_ILLEGAL_ARGUMENT_VALUE = 4,
    MGF_ERROR_UNDEFINED_REFERENCE = 5,
    MGF_ERROR_CAN_NOT_OPEN_INPUT_FILE = 6,
    MGF_ERROR_IN_INCLUDED_FILE = 7,
    MGF_ERROR_OUT_OF_MEMORY = 8,
    MGF_ERROR_FILE_SEEK_ERROR = 9,
    MGF_ERROR_UNMATCHED_CONTEXT_CLOSE = 12,
    MGF_NUMBER_OF_ERRORS = 13
};

  private:
    static const char *const MESSAGES[MGF_NUMBER_OF_ERRORS];

  public:
    static const char *message(int code);
};

#endif
