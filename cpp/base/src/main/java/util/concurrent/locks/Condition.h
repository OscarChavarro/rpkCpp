#ifndef __JAVA_CONDITION__
#define __JAVA_CONDITION__

namespace java {

/**
Emulation of the `java.util.concurrent.locks.Condition` interface, as given
by `ReentrantLock.newCondition()`. As in Java, the lock must be held (once)
when calling `await`, `signal` or `signalAll`.
*/
class Condition {
  protected:
    Condition() {}

  private:
    Condition(const Condition &) = delete;
    Condition &operator=(const Condition &) = delete;

  public:
    virtual ~Condition() {}

    /**
    Releases the lock until signalled (or spuriously woken up, as Java
    allows), then takes it again
    */
    virtual void await() = 0;
    virtual void signal() = 0;
    virtual void signalAll() = 0;
};

}

#endif
