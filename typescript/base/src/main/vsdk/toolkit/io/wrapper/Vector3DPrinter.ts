import { PrintStream } from "../../../../java/io/PrintStream.js";
import { Double } from "../../../../java/lang/Double.js";
import { Vector3Dd } from "../../common/linealAlgebra/Vector3Dd.js";

/**
Prints the coordinates of a vector, separated by spaces, as
`Double.toString` writes them (the same text in all the ports).
*/
export class Vector3DPrinter {
    public static print(vector: Vector3Dd, stream: PrintStream | null): void {
        if (stream === null) {
            return;
        }
        stream.print(
            Double.toString(vector.x()) + " " + Double.toString(vector.y()) + " " + Double.toString(vector.z()),
        );
    }
}
