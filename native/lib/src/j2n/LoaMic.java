package j2n;

import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import javax.microedition.io.StreamConnection;

/**
 * Connector.open("avtmic:") - loa mic cua may (runtime/tieng.c), cho Chien Truong Sinh Ton (app: CtLoa). Hoi truoc: System.getProperty("avt.mic") =
 * null (khong co), "1" (chi nghe duoc), "3" (nghe va noi duoc).
 *
 * Doc: b[off] = loai muon lay. 1 = goi tieng cua minh -> [seq][co][324 byte] ; 2 = trang thai -> [mic][do to cua minh][so nguoi][ma 4 byte, do to]*.
 * Tra ve so byte da ghi vao b tu off, 0 = chua co. Khong bao gio cho.
 * Ghi: [1][ma nguoi 4 byte][seq][co][uu tien][324 byte] = tieng cua nguoi khac ; [2][viec][a] = lenh (1 mic bat / tat, 2 loa bat / tat, 3 nhip).
 */
public final class LoaMic implements StreamConnection {
    private boolean dong;

    public static native int kn();

    static native int doc(byte[] b, int off, int len);

    static native int ghi(byte[] b, int off, int len);

    public static LoaMic open() throws IOException {
        if (kn() == 0) {
            throw new javax.microedition.io.ConnectionNotFoundException("avtmic");
        }
        return new LoaMic();
    }

    private void con() throws IOException {
        if (dong) {
            throw new IOException("da dong");
        }
    }

    public InputStream openInputStream() throws IOException {
        con();
        return new Vao();
    }

    public DataInputStream openDataInputStream() throws IOException {
        return new DataInputStream(openInputStream());
    }

    public OutputStream openOutputStream() throws IOException {
        con();
        return new Ra();
    }

    public DataOutputStream openDataOutputStream() throws IOException {
        return new DataOutputStream(openOutputStream());
    }

    /** dong: tat mic, tat loa */
    public void close() throws IOException {
        if (!dong) {
            dong = true;
            ghi(new byte[]{2, 1, 0}, 0, 3);
            ghi(new byte[]{2, 2, 0}, 0, 3);
        }
    }

    private static void kiem(byte[] b, int off, int len) {
        if (b == null) {
            throw new NullPointerException();
        }
        if (off < 0 || len < 0 || off + len > b.length || off + len < 0) {
            throw new IndexOutOfBoundsException();
        }
    }

    private final class Vao extends InputStream {
        public int read() {
            return -1;
        }

        public int read(byte[] b, int off, int len) throws IOException {
            kiem(b, off, len);
            con();
            return len == 0 ? 0 : doc(b, off, len);
        }
    }

    private final class Ra extends OutputStream {
        public void write(int v) throws IOException {
            throw new IOException("ghi ca goi");
        }

        public void write(byte[] b, int off, int len) throws IOException {
            kiem(b, off, len);
            con();
            if (len > 0 && ghi(b, off, len) < 0) {
                throw new IOException("goi sai");
            }
        }
    }
}
