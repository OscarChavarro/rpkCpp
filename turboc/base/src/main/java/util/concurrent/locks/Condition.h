#ifndef __CONDITION__
#define __CONDITION__

/**
Emulation of the `java.util.concurrent.locks.Condition` interface, as given
by `ReentrantLock.newCondition()`. As in Java, the lock must be held (once)
when calling `await`, `signal` or `signalAll`.
*/
class Condition {
  private:
    Condition(const Condition &other);
    Condition &operator=(const Condition &other);

  protected:
    Condition() {}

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

#endif
