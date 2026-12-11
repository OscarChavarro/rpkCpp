package vsdk.toolkit.galerkin.hierarchicalModel;

import vsdk.toolkit.common.logging.Logger;

/**
A link between two Galerkin elements: the handle of one row of the
GalerkinLinkTable of the solve, where its data lives (see that class). The
handles belong to the table: links are created with `create`,
`interactionDuplicate`, `uncountedDuplicate` or `createWork` and given
back with `interactionDestroy`, `release` or `releaseWork`, never copied.
*/
public class Interaction {
    private static int totalInteractions;
    private static int ccInteractions;
    private static int csInteractions;
    private static int scInteractions;
    private static int ssInteractions;

    private GalerkinLinkTable table;
    private int row;

    /** A handle without row; the table attaches its handles to their rows */
    Interaction() {
        table = null;
        row = -1;
    }

    void attach(GalerkinLinkTable inTable, int inRow) {
        table = inTable;
        row = inRow;
    }

    public GalerkinLinkTable getTable() {
        return table;
    }

    public int getRow() {
        return row;
    }

    public GalerkinElement getReceiverElement() {
        final int number = table.getReceiver(row);
        return number < 0 ? null : table.getElements().getElement(number);
    }

    public void setReceiverElement(GalerkinElement element) {
        table.setReceiver(row, element == null ? -1 : element.getNumber());
    }

    public GalerkinElement getSourceElement() {
        final int number = table.getSource(row);
        return number < 0 ? null : table.getElements().getElement(number);
    }

    public void setSourceElement(GalerkinElement element) {
        table.setSource(row, element == null ? -1 : element.getNumber());
    }

    /**
    Coupling coefficient of the index, stored top to bottom, left to right:
    the row has getCoefficientsPerLink coefficients of the table. Java: by
    index, where C++ getK returns the pointer to the coefficients of the row
    */
    public double getK(int index) {
        return table.getCoefficient(row, index);
    }

    public void setK(int index, double value) {
        table.setCoefficient(row, index, value);
    }

    /** Used for approximation error estimation over the link (always a single coefficient) */
    public double getDeltaK() {
        return table.getDeltaK(row);
    }

    public void setDeltaK(double value) {
        table.setDeltaK(row, value);
    }

    public byte getNumberOfBasisFunctionsOnReceiver() {
        return table.getReceiverBasisSize(row);
    }

    public void setNumberOfBasisFunctionsOnReceiver(byte value) {
        table.setReceiverBasisSize(row, value);
    }

    public byte getNumberOfBasisFunctionsOnSource() {
        return table.getSourceBasisSize(row);
    }

    public void setNumberOfBasisFunctionsOnSource(byte value) {
        table.setSourceBasisSize(row, value);
    }

    public byte getNumberOfReceiverCubaturePositions() {
        return table.getReceiverCubatureSize(row);
    }

    public void setNumberOfReceiverCubaturePositions(byte value) {
        table.setReceiverCubatureSize(row, value);
    }

    /** 255 ((byte)255 in Java) for full visibility, 0 for full occlusion */
    public byte getVisibility() {
        return table.getVisibility(row);
    }

    public void setVisibility(byte value) {
        table.setVisibility(row, value);
    }

    public static int getNumberOfInteractions() {
        return totalInteractions;
    }

    public static int getNumberOfClusterToClusterInteractions() {
        return ccInteractions;
    }

    public static int getNumberOfClusterToSurfaceInteractions() {
        return csInteractions;
    }

    public static int getNumberOfSurfaceToClusterInteractions() {
        return scInteractions;
    }

    public static int getNumberOfSurfaceToSurfaceInteractions() {
        return ssInteractions;
    }

    /** A new counted link in the link table of the state */
    public static Interaction create(
        GalerkinState galerkinState,
        GalerkinElement inReceiverElement,
        GalerkinElement inSourceElement,
        double[] inK,
        double inDeltaK,
        byte inNumberOfBasisFunctionsOnReceiver,
        byte inNumberOfBasisFunctionsOnSource,
        byte inNumberOfReceiverCubaturePositions,
        byte inVisibility)
    {
        GalerkinLinkTable links = galerkinState.getLinks();
        final int size = (inNumberOfBasisFunctionsOnReceiver & 0xFF) * (inNumberOfBasisFunctionsOnSource & 0xFF);
        if ( size > links.getCoefficientsPerLink() ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "create", "More coupling coefficients than the link table holds");
        }
        if ( (inNumberOfReceiverCubaturePositions & 0xFF) > 1 ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "interactionCreate", "Not yet implemented for higher order approximations");
        }
        Interaction newInteraction = links.allocate();
        newInteraction.setReceiverElement(inReceiverElement);
        newInteraction.setSourceElement(inSourceElement);
        newInteraction.setNumberOfBasisFunctionsOnReceiver(inNumberOfBasisFunctionsOnReceiver);
        newInteraction.setNumberOfBasisFunctionsOnSource(inNumberOfBasisFunctionsOnSource);
        newInteraction.setNumberOfReceiverCubaturePositions(inNumberOfReceiverCubaturePositions);
        newInteraction.setVisibility(inVisibility);
        for ( int i = 0; i < size; i++ ) {
            newInteraction.setK(i, inK[i]);
        }
        newInteraction.setDeltaK(inDeltaK);
        countCreated(newInteraction);
        return newInteraction;
    }

    /**
    A cleared row of the link table of the state, not counted, for a link
    under construction; give it back with releaseWork
    */
    public static Interaction createWork(GalerkinState galerkinState) {
        return galerkinState.getLinks().allocate();
    }

    public static void releaseWork(Interaction interaction) {
        interaction.table.release(interaction);
    }

    /** Gives back the row of a link without uncounting it (destruction of the hierarchy) */
    public static void release(Interaction interaction) {
        interaction.table.release(interaction);
    }

    /**
    Adds the interaction to the interaction counters
    */
    public static void countCreated(Interaction interaction) {
        totalInteractions++;
        if ( interaction.getReceiverElement().isCluster() ) {
            if ( interaction.getSourceElement().isCluster() ) {
                ccInteractions++;
            }
            else {
                scInteractions++;
            }
        }
        else {
            if ( interaction.getSourceElement().isCluster() ) {
                csInteractions++;
            }
            else {
                ssInteractions++;
            }
        }
    }

    /**
    A new row of the table of the interaction with the same data
    */
    private static Interaction allocateLike(Interaction interaction) {
        if ( (interaction.getNumberOfReceiverCubaturePositions() & 0xFF) > 1 ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "interactionCreate", "Not yet implemented for higher order approximations");
        }
        GalerkinLinkTable links = interaction.table;
        Interaction newInteraction = links.allocate();
        links.setReceiver(newInteraction.row, links.getReceiver(interaction.row));
        links.setSource(newInteraction.row, links.getSource(interaction.row));
        newInteraction.setNumberOfBasisFunctionsOnReceiver(interaction.getNumberOfBasisFunctionsOnReceiver());
        newInteraction.setNumberOfBasisFunctionsOnSource(interaction.getNumberOfBasisFunctionsOnSource());
        newInteraction.setNumberOfReceiverCubaturePositions(interaction.getNumberOfReceiverCubaturePositions());
        newInteraction.setVisibility(interaction.getVisibility());
        final int size = (interaction.getNumberOfBasisFunctionsOnReceiver() & 0xFF) * (interaction.getNumberOfBasisFunctionsOnSource() & 0xFF);
        for ( int i = 0; i < size; i++ ) {
            newInteraction.setK(i, interaction.getK(i));
        }
        newInteraction.setDeltaK(interaction.getDeltaK());
        return newInteraction;
    }

    /**
    Same as interactionDuplicate, but the copy is not counted: for threads that
    create interactions which a single thread counts later (countCreated)
    */
    public static Interaction uncountedDuplicate(Interaction interaction) {
        return allocateLike(interaction);
    }

    public static Interaction interactionDuplicate(Interaction interaction) {
        Interaction newInteraction = allocateLike(interaction);
        countCreated(newInteraction);
        return newInteraction;
    }

    /** Uncounts the link and gives back its row */
    public static void interactionDestroy(Interaction interaction) {
        totalInteractions--;
        if ( interaction.getReceiverElement().isCluster() ) {
            if ( interaction.getSourceElement().isCluster() ) {
                ccInteractions--;
            }
            else {
                scInteractions--;
            }
        }
        else {
            if ( interaction.getSourceElement().isCluster() ) {
                csInteractions--;
            }
            else {
                ssInteractions--;
            }
        }
        interaction.table.release(interaction);
    }
}
