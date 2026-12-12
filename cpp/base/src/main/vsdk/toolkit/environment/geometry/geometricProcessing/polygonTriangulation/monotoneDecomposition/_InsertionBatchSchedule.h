#ifndef __INSERTION_BATCH_SCHEDULE__
#define __INSERTION_BATCH_SCHEDULE__

/**
Number of segments of each part of the algorithm of [SEID1991].3.
*/
class _InsertionBatchSchedule {
  private:
    static double log2Value(double x);

  public:
    /**
    @return log* n: the largest h such that the logarithm applied h times to n is
    not less than 1
    */
    static int mathLogStarN(int n);

    /**
    @return N(h): n divided by the logarithm applied h times to n, rounded up
    */
    static int mathN(int n, int h);
};

#endif
