package javax.microedition.media.control;

import java.io.OutputStream;
import javax.microedition.media.Control;
import javax.microedition.media.MediaException;

/** v8h-87: chi de bien dich (app native thu am qua j2n.Thoai, khong qua MMAPI) */
public interface RecordControl extends Control {
    void setRecordStream(OutputStream stream);

    void setRecordLocation(String locator) throws java.io.IOException, MediaException;

    String getContentType();

    void startRecord();

    void stopRecord();

    void commit() throws java.io.IOException;

    int setRecordSizeLimit(int size) throws MediaException;

    void reset() throws java.io.IOException;
}
