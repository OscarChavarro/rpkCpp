package vsdk.toolkit.app;

import vsdk.toolkit.common.VSDK;

public class Main {
    public static void main(String[] args) {
        String[] argv = new String[args == null ? 1 : args.length + 1];
        argv[0] = "rpk";
        if ( args != null ) {
            System.arraycopy(args, 0, argv, 1, args.length);
        }

        RpkApplication application = new RpkApplication(VSDK.EPSILON);
        int result = application.entryPoint(argv.length, argv, VSDK.EPSILON);
        System.exit(result);
    }
}
