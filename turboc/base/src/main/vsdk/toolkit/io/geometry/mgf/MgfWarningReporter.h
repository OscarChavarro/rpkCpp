#ifndef __MGF_WARNING_REPORTER__
#define __MGF_WARNING_REPORTER__

/**
Receiver of the warnings a scene builder finds in what the MGF reader gives
it; the reader reports them at the position of the input being read
*/
class MgfWarningReporter {
  public:
    virtual ~MgfWarningReporter();
    /// BORROW: `messageRef`: valid during the call; never deleted here.
    virtual void warning(const char *messageRef) = 0;
};

inline
MgfWarningReporter::~MgfWarningReporter() {
}

#endif
