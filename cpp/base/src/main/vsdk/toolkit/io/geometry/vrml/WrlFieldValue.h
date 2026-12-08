#ifndef __WRL_FIELD_VALUE__
#define __WRL_FIELD_VALUE__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlFieldType.h"

class WrlNode;

/**
The value of a VRML field: its type and its contents. Numeric types keep
their numbers in order (an SFBool is 0 or 1; an SFImage is its width,
height, number of components and then one integer per pixel); string types
keep their strings, and node types their nodes (an SFNode that is NULL has
no node). The nodes belong to the `WrlDocument`, not to the value.
*/
class WrlFieldValue {
  private:
    WrlFieldTypeId type;
    java::ArrayList<double> numbers;
    java::ArrayList<java::String> strings;
    java::ArrayList<const WrlNode *> nodes;

  public:
    /// An empty value of unknown type
    WrlFieldValue();
    WrlFieldValue(
        WrlFieldTypeId inType,
        const java::ArrayList<double> &inNumbers,
        const java::ArrayList<java::String> &inStrings,
        const java::ArrayList<const WrlNode *> &inNodes);

    static WrlFieldValue ofNumbers(WrlFieldTypeId type, const java::ArrayList<double> &numbers);
    static WrlFieldValue ofStrings(WrlFieldTypeId type, const java::ArrayList<java::String> &strings);
    static WrlFieldValue ofNodes(WrlFieldTypeId type, const java::ArrayList<const WrlNode *> &nodes);
    static WrlFieldValue ofBoolean(bool value);
    static WrlFieldValue ofNumber(WrlFieldTypeId type, double value);
    static WrlFieldValue ofString(const java::String &value);

    WrlFieldTypeId getType() const;
    bool isKnown() const;

    int getNumberCount() const;
    double getNumber(int index) const;
    int getStringCount() const;
    const java::String &getString(int index) const;
    int getNodeCount() const;
    const WrlNode *getNode(int index) const;

    /// The first number as a boolean (an SFBool), false when there is none
    bool getBoolean() const;

    /**
    Number of single values: 1 for a single-valued type (0 for a NULL
    SFNode), the count of values for a multiple-valued one
    */
    int getValueCount() const;

    /// Same type and contents (nodes compared by identity)
    bool equals(const WrlFieldValue &other) const;
};

#endif
