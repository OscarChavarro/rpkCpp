#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlFieldValue.h"

WrlFieldValue::WrlFieldValue():
    type(WRL_UNKNOWN_FIELD_TYPE),
    numbers(),
    strings(),
    nodes()
{
}

WrlFieldValue::WrlFieldValue(
    WrlFieldTypeId inType,
    const ArrayList<double> &inNumbers,
    const ArrayList<String> &inStrings,
    const ArrayList<const WrlNode *> &inNodes):
    type(inType),
    numbers(inNumbers),
    strings(inStrings),
    nodes(inNodes)
{
}

WrlFieldValue
WrlFieldValue::ofNumbers(WrlFieldTypeId type, const ArrayList<double> &numbers)
{
    return WrlFieldValue(type, numbers, ArrayList<String>(), ArrayList<const WrlNode *>());
}

WrlFieldValue
WrlFieldValue::ofStrings(WrlFieldTypeId type, const ArrayList<String> &strings)
{
    return WrlFieldValue(type, ArrayList<double>(), strings, ArrayList<const WrlNode *>());
}

WrlFieldValue
WrlFieldValue::ofNodes(WrlFieldTypeId type, const ArrayList<const WrlNode *> &nodes)
{
    return WrlFieldValue(type, ArrayList<double>(), ArrayList<String>(), nodes);
}

WrlFieldValue
WrlFieldValue::ofBoolean(BOOLEAN value)
{
    return ofNumber(WRL_SFBOOL, value ? 1.0 : 0.0);
}

WrlFieldValue
WrlFieldValue::ofNumber(WrlFieldTypeId type, double value)
{
    ArrayList<double> list;
    list.add(value);
    return ofNumbers(type, list);
}

WrlFieldValue
WrlFieldValue::ofString(const String &value)
{
    ArrayList<String> list;
    list.add(value);
    return ofStrings(WRL_SFSTRING, list);
}

WrlFieldTypeId
WrlFieldValue::getType() const
{
    return type;
}

BOOLEAN
WrlFieldValue::isKnown() const
{
    return type != WRL_UNKNOWN_FIELD_TYPE;
}

int
WrlFieldValue::getNumberCount() const
{
    return ((int)(numbers.size()));
}

double
WrlFieldValue::getNumber(int index) const
{
    return numbers.get(index);
}

int
WrlFieldValue::getStringCount() const
{
    return ((int)(strings.size()));
}

const String &
WrlFieldValue::getString(int index) const
{
    return strings.get(index);
}

int
WrlFieldValue::getNodeCount() const
{
    return ((int)(nodes.size()));
}

const WrlNode *
WrlFieldValue::getNode(int index) const
{
    return nodes.get(index);
}

BOOLEAN
WrlFieldValue::getBoolean() const
{
    return numbers.size() > 0 && numbers.get(0) != 0.0;
}

int
WrlFieldValue::getValueCount() const
{
    if ( !WrlFieldType::isMultiple(type) ) {
        if ( type == WRL_SFNODE ) {
            return getNodeCount();
        }
        return 1;
    }
    if ( type == WRL_MFNODE ) {
        return getNodeCount();
    }
    if ( type == WRL_MFSTRING ) {
        return getStringCount();
    }
    return getNumberCount() / WrlFieldType::getComponents(type);
}

BOOLEAN
WrlFieldValue::equals(const WrlFieldValue &other) const
{
    if ( type != other.type || numbers.size() != other.numbers.size() ||
         strings.size() != other.strings.size() || nodes.size() != other.nodes.size() ) {
        return FALSE;
    }
    long i;
    for ( i = 0; i < numbers.size(); i++ ) {
        if ( numbers.get(i) != other.numbers.get(i) ) {
            return FALSE;
        }
    }
    for ( i = 0; i < strings.size(); i++ ) {
        if ( !strings.get(i).equals(other.strings.get(i)) ) {
            return FALSE;
        }
    }
    for ( i = 0; i < nodes.size(); i++ ) {
        if ( nodes.get(i) != other.nodes.get(i) ) {
            return FALSE;
        }
    }
    return TRUE;
}
