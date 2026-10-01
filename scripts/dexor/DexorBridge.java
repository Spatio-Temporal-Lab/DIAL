import Experiment.TestBuilder;
import enums.AlgorithmEnums;
import enums.DataTypeEnums;

public final class DexorBridge {
    public static void main(String[] args) {
        TestBuilder test = new TestBuilder(
                DataTypeEnums.DOUBLE,
                args[0],
                args[1],
                args[2],
                "",
                new AlgorithmEnums[]{AlgorithmEnums.DeXOR});
        test.test_comp();
        test.test_decomp();
        test.write_results();
    }
}
