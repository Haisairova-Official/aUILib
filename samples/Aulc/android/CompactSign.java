// Build helper for small, unsigned, zipaligned APKs without ZIP64 or comments.
// Build Tools 35's apksig computes all v2 signatures and digests. Compose the
// standard v2 container without optional fs-verity alignment for our tiny APK.
import com.android.apksig.KeyConfig;
import com.android.apksig.internal.apk.ApkSigningBlockUtils.SignerConfig;
import com.android.apksig.internal.apk.v2.V2SchemeSigner;
import com.android.apksig.util.DataSources;
import com.android.apksig.util.RunnablesExecutor;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.security.KeyStore;
import java.security.PrivateKey;
import java.security.cert.X509Certificate;
import java.util.List;

class CompactSign {
    public static void main(String[] args) throws Exception {
        byte[] apk = Files.readAllBytes(Path.of(args[1]));
        int end = apk.length - 22;
        var zip = ByteBuffer.wrap(apk).order(ByteOrder.LITTLE_ENDIAN);
        int cd = zip.getInt(end + 16);
        if (zip.getInt(end) != 0x06054b50 || zip.getShort(end + 20) != 0 ||
            cd <= 0 || cd >= end || zip.getInt(cd) != 0x02014b50 ||
            zip.getInt(end + 12) != end - cd)
            throw new IllegalArgumentException("Expected an aligned Aulc ZIP without comments");

        char[] pass = "android".toCharArray();
        var store = KeyStore.getInstance(Path.of(args[0]).toFile(), pass);
        var cert = (X509Certificate) store.getCertificate("auidebug");
        var signer = new SignerConfig();
        signer.keyConfig = new KeyConfig.Jca((PrivateKey) store.getKey("auidebug", pass));
        signer.certificates = List.of(cert);
        signer.signatureAlgorithms = V2SchemeSigner.getSuggestedSignatureAlgorithms(
            cert.getPublicKey(), 24, false, false);

        var source = DataSources.asDataSource(zip);
        var pair = V2SchemeSigner.generateApkSignatureSchemeV2Block(
            RunnablesExecutor.SINGLE_THREADED, source.slice(0, cd), source.slice(cd, end - cd),
            source.slice(end, 22), List.of(signer), false).signingSchemeBlock;
        byte[] signature = pair.getFirst();
        int size = 44 + signature.length; // size + one ID/value pair + size + magic
        zip.putInt(end + 16, cd + size);
        var out = ByteBuffer.allocate(apk.length + size).order(ByteOrder.LITTLE_ENDIAN);
        out.put(apk, 0, cd).putLong(size - 8).putLong(signature.length + 4)
           .putInt(pair.getSecond()).put(signature).putLong(size - 8)
           .put("APK Sig Block 42".getBytes(StandardCharsets.US_ASCII))
           .put(apk, cd, apk.length - cd);
        Files.write(Path.of(args[2]), out.array());
    }
}
