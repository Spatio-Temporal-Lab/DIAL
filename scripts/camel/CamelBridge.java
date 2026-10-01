import org.urbcomp.startdb.compress.camel.compressor.CamelCompressor;
import org.urbcomp.startdb.compress.camel.compressor.ICompressor;
import org.urbcomp.startdb.compress.camel.decompressor.CamelDecompressorOS;
import org.urbcomp.startdb.compress.camel.decompressor.IDecompressor;

import java.io.BufferedReader;
import java.io.BufferedWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Locale;

public final class CamelBridge {
    private static final int BLOCK_SIZE = 1000;

    public static void main(String[] args) throws Exception {
        Path dataDir = Paths.get(args[0]);
        Path output = Paths.get(args[1]);
        List<Path> datasets = new ArrayList<Path>();
        try (java.util.stream.Stream<Path> paths = Files.list(dataDir)) {
            paths.filter(path -> path.getFileName().toString().endsWith(".csv"))
                    .forEach(datasets::add);
        }
        Collections.sort(datasets);

        try (BufferedWriter writer = Files.newBufferedWriter(
                output, StandardCharsets.UTF_8)) {
            writer.write("FileName\tCompressorRatio\tCompressionTime"
                    + "\tDecompressionTime\tStatus");
            writer.newLine();
            for (Path dataset : datasets) {
                writer.write(runDataset(dataset));
                writer.newLine();
            }
        }
    }

    private static String runDataset(Path dataset) throws Exception {
        long blocks = 0;
        long compressedBits = 0;
        long compressionNs = 0;
        long decompressionNs = 0;
        String status = "ok";
        double[] values = new double[BLOCK_SIZE];
        int used = 0;

        try (BufferedReader reader = Files.newBufferedReader(
                dataset, StandardCharsets.UTF_8)) {
            String line;
            while ((line = reader.readLine()) != null) {
                values[used++] = Double.parseDouble(line);
                if (used < BLOCK_SIZE) {
                    continue;
                }

                ICompressor compressor = new CamelCompressor();
                long start = System.nanoTime();
                for (double value : values) {
                    compressor.addValue(value);
                }
                compressor.close();
                compressionNs += System.nanoTime() - start;
                compressedBits += compressor.getSize();

                IDecompressor decompressor =
                        new CamelDecompressorOS(compressor.getBytes());
                start = System.nanoTime();
                List<Double> restored = decompressor.decompress();
                for (int index = 0; index < BLOCK_SIZE; index++) {
                    if (values[index] != restored.get(index).doubleValue()) {
                        status = "value_mismatch";
                        break;
                    }
                }
                decompressionNs += System.nanoTime() - start;
                blocks++;
                if (!status.equals("ok")) {
                    break;
                }
                used = 0;
            }
        }

        if (blocks == 0) {
            status = "no_complete_block";
        }
        double ratio = blocks == 0
                ? 0.0
                : compressedBits / (blocks * BLOCK_SIZE * 64.0);
        double compressionTime = blocks == 0
                ? 0.0
                : compressionNs / 1000.0 / blocks;
        double decompressionTime = blocks == 0
                ? 0.0
                : decompressionNs / 1000.0 / blocks;
        return String.format(
                Locale.ROOT,
                "%s\t%.12g\t%.12g\t%.12g\t%s",
                dataset.getFileName().toString(),
                ratio,
                compressionTime,
                decompressionTime,
                status);
    }
}
