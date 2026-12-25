#ifndef __WRL_FIELD_VALUE__
#define __WRL_FIELD_VALUE__

#include "vsdk/toolkit/common/VSDK.h"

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
    ArrayList<double> numbers;
    ArrayList<String> strings;
    /// ARENA: node of the document tables; deleted with its `WrlDocument`.
    ArrayList<const WrlNode *> nodes;

  public:
    /// An empty value of unknown type
    WrlFieldValue();
    WrlFieldValue(
        WrlFieldTypeId inType,
        const ArrayList<double> &inNumbers,
        const ArrayList<String> &inStrings,
        const ArrayList<const WrlNode *> &inNodes);

    static WrlFieldValue ofNumbers(WrlFieldTypeId type, const ArrayList<double> &numbers);
    static WrlFieldValue ofStrings(WrlFieldTypeId type, const ArrayList<String> &strings);
    static WrlFieldValue ofNodes(WrlFieldTypeId type, const ArrayList<const WrlNode *> &nodes);
    static WrlFieldValue ofBoolean(BOOLEAN value);
    static WrlFieldValue ofNumber(WrlFieldTypeId type, double value);
    static WrlFieldValue ofString(const String &value);

    WrlFieldTypeId getType() const;
    BOOLEAN isKnown() const;

    int getNumberCount() const;
    double getNumber(int index) const;
    int getStringCount() const;
    const String &getString(int index) const;
    int getNodeCount() const;
    /// ARENA (return): node of the document tables; deleted with its `WrlDocument`.
    const WrlNode *getNode(int index) const;

    /// The first number as a boolean (an SFBool), false when there is none
    BOOLEAN getBoolean() const;

    /**
    Number of single values: 1 for a single-valued type (0 for a NULL
    SFNode), the count of values for a multiple-valued one
    */
    int getValueCount() const;

    /// Same type and contents (nodes compared by identity)
    BOOLEAN equals(const WrlFieldValue &other) const;
};

#endif
