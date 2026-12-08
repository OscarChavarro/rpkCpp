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
    const java::ArrayList<double> &inNumbers,
    const java::ArrayList<java::String> &inStrings,
    const java::ArrayList<const WrlNode *> &inNodes):
    type(inType),
    numbers(inNumbers),
    strings(inStrings),
    nodes(inNodes)
{
}

WrlFieldValue
WrlFieldValue::ofNumbers(WrlFieldTypeId type, const java::ArrayList<double> &numbers)
{
    return WrlFieldValue(type, numbers, java::ArrayList<java::String>(), java::ArrayList<const WrlNode *>());
}

WrlFieldValue
WrlFieldValue::ofStrings(WrlFieldTypeId type, const java::ArrayList<java::String> &strings)
{
    return WrlFieldValue(type, java::ArrayList<double>(), strings, java::ArrayList<const WrlNode *>());
}

WrlFieldValue
WrlFieldValue::ofNodes(WrlFieldTypeId type, const java::ArrayList<const WrlNode *> &nodes)
{
    return WrlFieldValue(type, java::ArrayList<double>(), java::ArrayList<java::String>(), nodes);
}

WrlFieldValue
WrlFieldValue::ofBoolean(bool value)
{
    return ofNumber(WRL_SFBOOL, value ? 1.0 : 0.0);
}

WrlFieldValue
WrlFieldValue::ofNumber(WrlFieldTypeId type, double value)
{
    java::ArrayList<double> list;
    list.add(value);
    return ofNumbers(type, list);
}

WrlFieldValue
WrlFieldValue::ofString(const java::String &value)
{
    java::ArrayList<java::String> list;
    list.add(value);
    return ofStrings(WRL_SFSTRING, list);
}

WrlFieldTypeId
WrlFieldValue::getType() const
{
    return type;
}

bool
WrlFieldValue::isKnown() const
{
    return type != WRL_UNKNOWN_FIELD_TYPE;
}

int
WrlFieldValue::getNumberCount() const
{
    return static_cast<int>(numbers.size());
}

double
WrlFieldValue::getNumber(int index) const
{
    return numbers.get(index);
}

int
WrlFieldValue::getStringCount() const
{
    return static_cast<int>(strings.size());
}

const java::String &
WrlFieldValue::getString(int index) const
{
    return strings.get(index);
}

int
WrlFieldValue::getNodeCount() const
{
    return static_cast<int>(nodes.size());
}

const WrlNode *
WrlFieldValue::getNode(int index) const
{
    return nodes.get(index);
}

bool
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

bool
WrlFieldValue::equals(const WrlFieldValue &other) const
{
    if ( type != other.type || numbers.size() != other.numbers.size() ||
         strings.size() != other.strings.size() || nodes.size() != other.nodes.size() ) {
        return false;
    }
    for ( long i = 0; i < numbers.size(); i++ ) {
        if ( numbers.get(i) != other.numbers.get(i) ) {
            return false;
        }
    }
    for ( long i = 0; i < strings.size(); i++ ) {
        if ( !strings.get(i).equals(other.strings.get(i)) ) {
            return false;
        }
    }
    for ( long i = 0; i < nodes.size(); i++ ) {
        if ( nodes.get(i) != other.nodes.get(i) ) {
            return false;
        }
    }
    return true;
}
