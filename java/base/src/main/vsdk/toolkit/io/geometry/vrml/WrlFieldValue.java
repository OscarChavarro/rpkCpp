package vsdk.toolkit.io.geometry.vrml;

import java.util.ArrayList;

/**
The value of a VRML field: its type and its contents. Numeric types keep
their numbers in order (an SFBool is 0 or 1; an SFImage is its width,
height, number of components and then one integer per pixel); string types
keep their strings, and node types their nodes (an SFNode that is NULL has
no node). The nodes belong to the `WrlDocument`, not to the value.
*/
public class WrlFieldValue {
    private WrlFieldTypeId type;

    private ArrayList<Double> numbers;

    private ArrayList<String> strings;

    private ArrayList<WrlNode> nodes;

    /**
    An empty value of unknown type
    */
    public WrlFieldValue()
    {
        this.type = WrlFieldTypeId.WRL_UNKNOWN_FIELD_TYPE;
        this.numbers = new ArrayList<Double>();
        this.strings = new ArrayList<String>();
        this.nodes = new ArrayList<WrlNode>();
        
    }

    public WrlFieldValue(WrlFieldTypeId inType, ArrayList<Double> inNumbers, ArrayList<String> inStrings, ArrayList<WrlNode> inNodes)
    {
        this.type = inType;
        this.numbers = new ArrayList<Double>(inNumbers);
        this.strings = new ArrayList<String>(inStrings);
        this.nodes = new ArrayList<WrlNode>(inNodes);
        
    }

    public static WrlFieldValue ofNumbers(WrlFieldTypeId type, ArrayList<Double> numbers)
    {
        return new WrlFieldValue(type, numbers, new ArrayList<String>(), new ArrayList<WrlNode>());
    }

    public static WrlFieldValue ofStrings(WrlFieldTypeId type, ArrayList<String> strings)
    {
        return new WrlFieldValue(type, new ArrayList<Double>(), strings, new ArrayList<WrlNode>());
    }

    public static WrlFieldValue ofNodes(WrlFieldTypeId type, ArrayList<WrlNode> nodes)
    {
        return new WrlFieldValue(type, new ArrayList<Double>(), new ArrayList<String>(), nodes);
    }

    public static WrlFieldValue ofBoolean(boolean value)
    {
        return ofNumber(WrlFieldTypeId.WRL_SFBOOL, value ? 1.0 : 0.0);
    }

    public static WrlFieldValue ofNumber(WrlFieldTypeId type, double value)
    {
        ArrayList<Double> list = new ArrayList<Double>();
        list.add(value);
        return ofNumbers(type, list);
    }

    public static WrlFieldValue ofString(String value)
    {
        ArrayList<String> list = new ArrayList<String>();
        list.add(value);
        return ofStrings(WrlFieldTypeId.WRL_SFSTRING, list);
    }

    public WrlFieldTypeId getType()
    {
        return type;
    }

    public boolean isKnown()
    {
        return type != WrlFieldTypeId.WRL_UNKNOWN_FIELD_TYPE;
    }

    public int getNumberCount()
    {
        return (int)(numbers.size());
    }

    public double getNumber(int index)
    {
        return numbers.get(index);
    }

    public int getStringCount()
    {
        return (int)(strings.size());
    }

    public String getString(int index)
    {
        return strings.get(index);
    }

    public int getNodeCount()
    {
        return (int)(nodes.size());
    }

    public WrlNode getNode(int index)
    {
        return nodes.get(index);
    }

    /**
    The first number as a boolean (an SFBool), false when there is none
    */
    public boolean getBoolean()
    {
        return numbers.size() > 0 && numbers.get(0) != 0.0;
    }

    /**
    Number of single values: 1 for a single-valued type (0 for a NULL
    SFNode), the count of values for a multiple-valued one
    */
    public int getValueCount()
    {
        if ( !WrlFieldType.isMultiple(type) ) {
            if ( type == WrlFieldTypeId.WRL_SFNODE ) {
                return getNodeCount();
            }
            return 1;
        }
        if ( type == WrlFieldTypeId.WRL_MFNODE ) {
            return getNodeCount();
        }
        if ( type == WrlFieldTypeId.WRL_MFSTRING ) {
            return getStringCount();
        }
        return getNumberCount() / WrlFieldType.getComponents(type);
    }

    /**
    Same type and contents (nodes compared by identity)
    */
    public boolean equals(WrlFieldValue other)
    {
        if ( type != other.type || numbers.size() != other.numbers.size() ||
             strings.size() != other.strings.size() || nodes.size() != other.nodes.size() ) {
            return false;
        }
        for ( int i = 0; i < numbers.size(); i++ ) {
            if ( numbers.get(i).doubleValue() != other.numbers.get(i).doubleValue() ) {
                return false;
            }
        }
        for ( int i = 0; i < strings.size(); i++ ) {
            if ( !strings.get(i).equals(other.strings.get(i)) ) {
                return false;
            }
        }
        for ( int i = 0; i < nodes.size(); i++ ) {
            if ( nodes.get(i) != other.nodes.get(i) ) {
                return false;
            }
        }
        return true;
    }
}
