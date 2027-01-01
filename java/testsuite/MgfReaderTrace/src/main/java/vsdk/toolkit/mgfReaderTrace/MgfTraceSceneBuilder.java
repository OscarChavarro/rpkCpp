package vsdk.toolkit.mgfReaderTrace;

import java.io.PrintStream;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.PhongLobe;
import vsdk.toolkit.environment.material.PhongMaterial;
import vsdk.toolkit.io.geometry.mgf.MgfColor;
import vsdk.toolkit.io.geometry.mgf.MgfMaterial;
import vsdk.toolkit.io.geometry.mgf.MgfMaterialComponent;
import vsdk.toolkit.io.geometry.mgf.MgfMaterialConverter;
import vsdk.toolkit.io.geometry.mgf.MgfMaterialDefinition;
import vsdk.toolkit.io.geometry.mgf.MgfSceneBuilder;
import vsdk.toolkit.io.geometry.mgf.MgfWarningReporter;

/**
Scene builder that writes every call the MGF reader makes, with its arguments
and result, one line per call, and passes the call on to another builder,
whose results it returns. Doubles are written in hexadecimal, as C's %a, so
two traces are equal only when every value is equal to the bit, and this
trace can be compared with the C++ one. It is the gate of
doc/mgfPortsPlan.md. A material is written twice: the MGF record the reader
gives ("materialRecord") and its lobes by an MgfMaterialConverter, the
default one unless changed through getConverter ("defineMaterial").
*/
public final class MgfTraceSceneBuilder implements MgfSceneBuilder {
    private final MgfSceneBuilder target;
    private final PrintStream output;
    private final MgfMaterialConverter converter;

    public MgfTraceSceneBuilder(MgfSceneBuilder inTarget, PrintStream inOutput)
    {
        target = inTarget;
        output = inOutput;
        converter = new MgfMaterialConverter();
    }

    /**
    A double as glibc's printf("%a"): "0x1.8p+1", "-0x0p+0",
    "0x0.0000000000001p-1022" for subnormals, "inf" and "nan"
    */
    static String hex(double value)
    {
        long bits = Double.doubleToRawLongBits(value);
        String sign = bits < 0 ? "-" : "";
        int exponent = (int)((bits >>> 52) & 0x7ff);
        long mantissa = bits & 0xfffffffffffffL;
        if ( exponent == 0x7ff ) {
            return mantissa == 0 ? sign + "inf" : sign + "nan";
        }
        String digits = String.format("%013x", mantissa).replaceFirst("0+$", "");
        String fraction = digits.isEmpty() ? "" : "." + digits;
        if ( exponent == 0 ) {
            if ( mantissa == 0 ) {
                return sign + "0x0p+0";
            }
            return sign + "0x0" + fraction + "p-1022";
        }
        int e = exponent - 1023;
        return sign + "0x1" + fraction + "p" + (e < 0 ? "-" : "+") + Math.abs(e);
    }

    private void writeLobe(String label, PhongLobe lobe)
    {
        if ( lobe == null ) {
            output.print(" " + label + "=none");
            return;
        }
        ColorRgb d = lobe.getDiffuse();
        ColorRgb s = lobe.getNonDiffuse();
        output.print(" " + label + "=(" + hex(d.getR()) + " " + hex(d.getG()) + " " + hex(d.getB()) +
            " | " + hex(s.getR()) + " " + hex(s.getG()) + " " + hex(s.getB()) + " | " + hex(lobe.getExponent()) + ")");
    }

    /**
    A component: value, roughness, the representations the color was given in,
    and its (x, y), efficacy and spectrum, all computed
    */
    private void writeComponent(String label, MgfMaterialComponent component)
    {
        MgfColor given = component.getColor();
        MgfColor color = given.withRepresentation(MgfColor.XY_IS_SET | MgfColor.SPECTRUM_IS_SET | MgfColor.EFFICACY_IS_SET);
        StringBuilder line = new StringBuilder();
        line.append(" ").append(label).append("=(").append(hex(component.getValue())).append(" ").append(hex(component.getRoughness()))
            .append(" | flags=").append(Integer.toOctalString(given.getFlags()))
            .append(" xy=(").append(hex(color.getChromaticityX())).append(" ").append(hex(color.getChromaticityY()))
            .append(") eff=").append(hex(color.getEfficacyInLumensPerWatt())).append(" spectrum=");
        for ( int i = 0; i < MgfColor.NUMBER_OF_SPECTRAL_SAMPLES; i++ ) {
            line.append(i == 0 ? "" : ",").append(color.getSample(i));
        }
        line.append(")");
        output.print(line);
    }

    private void writeRecord(MgfMaterialDefinition definition)
    {
        MgfMaterial material = definition.getMaterial();
        output.print("materialRecord '" + definition.getName() + "' sides=" + (material.isSided() ? 1 : 2) +
            " ir=(" + hex(material.getRefractionIndexReal()) + " " + hex(material.getRefractionIndexImaginary()) + ")");
        writeComponent("rd", material.getDiffuseReflection());
        writeComponent("td", material.getDiffuseTransmission());
        writeComponent("ed", material.getDiffuseEmission());
        writeComponent("rs", material.getSpecularReflection());
        writeComponent("ts", material.getSpecularTransmission());
        output.print("\n");
    }

    public MgfMaterialConverter getConverter()
    {
        return converter;
    }

    @Override
    public int defineMaterial(MgfMaterialDefinition definition, MgfWarningReporter warnings)
    {
        int handle = target.defineMaterial(definition, warnings);
        writeRecord(definition);
        PhongMaterial material = converter.convert(definition, null);
        output.print("defineMaterial '" + definition.getName() + "'");
        writeLobe("emission", material.getEmission());
        writeLobe("reflection", material.getReflection());
        writeLobe("transmission", material.getTransmission());
        output.print(" ir=(" + hex(material.getStoredRefractionIndexReal()) + " " + hex(material.getStoredRefractionIndexImaginary()) +
            ") sided=" + (definition.isSided() ? 1 : 0) + " -> " + handle + "\n");
        return handle;
    }

    @Override
    public void selectMaterial(int materialHandle)
    {
        output.print("selectMaterial " + materialHandle + "\n");
        target.selectMaterial(materialHandle);
    }

    @Override
    public void beginSurface()
    {
        output.print("beginSurface\n");
        target.beginSurface();
    }

    @Override
    public boolean endSurface(String objectName)
    {
        boolean kept = target.endSurface(objectName);
        output.print("endSurface '" + objectName + "' -> " + (kept ? 1 : 0) + "\n");
        return kept;
    }

    @Override
    public boolean beginObject()
    {
        boolean opened = target.beginObject();
        output.print("beginObject -> " + (opened ? 1 : 0) + "\n");
        return opened;
    }

    @Override
    public int endObject()
    {
        int result = target.endObject();
        output.print("endObject -> " + result + "\n");
        return result;
    }

    @Override
    public void beginScene()
    {
        output.print("beginScene\n");
        target.beginScene();
    }

    @Override
    public void endScene()
    {
        output.print("endScene\n");
        target.endScene();
    }

    @Override
    public int addVertex(Vector3Dd point, Vector3Dd normal)
    {
        int handle = target.addVertex(point, normal);
        StringBuilder line = new StringBuilder();
        line.append("addVertex (").append(hex(point.x())).append(" ").append(hex(point.y())).append(" ").append(hex(point.z())).append(")");
        if ( normal != null ) {
            line.append(" n=(").append(hex(normal.x())).append(" ").append(hex(normal.y())).append(" ").append(hex(normal.z())).append(")");
        }
        line.append(" -> ").append(handle).append("\n");
        output.print(line);
        return handle;
    }

    @Override
    public void addBackVertex(int vertexHandle)
    {
        output.print("addBackVertex " + vertexHandle + "\n");
        target.addBackVertex(vertexHandle);
    }

    @Override
    public void addFace(int numberOfVertices, int[] vertexHandles, boolean reversed, boolean withBackFace)
    {
        StringBuilder line = new StringBuilder("addFace");
        for ( int i = 0; i < numberOfVertices; i++ ) {
            line.append(" ").append(vertexHandles[i]);
        }
        line.append(" reversed=").append(reversed ? 1 : 0).append(" back=").append(withBackFace ? 1 : 0).append("\n");
        output.print(line);
        target.addFace(numberOfVertices, vertexHandles, reversed, withBackFace);
    }
}
