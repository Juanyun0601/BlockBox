package com.blockbox.launcher;

import android.security.keystore.KeyGenParameterSpec;
import android.security.keystore.KeyProperties;
import android.util.Base64;

import java.security.Key;
import java.security.KeyStore;

import javax.crypto.Cipher;
import javax.crypto.KeyGenerator;
import javax.crypto.SecretKey;
import javax.crypto.spec.GCMParameterSpec;

/**
 * Seals Starling account secrets with the same Android Keystore alias and format the
 * embedded engine uses ({@code StarlingActivity.sealSecret}). The plaintext never leaves
 * the app and is never written unsealed.
 */
public final class StarlingSecretHelper {
    private static final String ALIAS = "starling-account";

    private StarlingSecretHelper() {
    }

    private static SecretKey secretKey() throws Exception {
        KeyStore store = KeyStore.getInstance("AndroidKeyStore");
        store.load(null);
        Key key = store.getKey(ALIAS, null);
        if (key instanceof SecretKey) {
            return (SecretKey) key;
        }
        KeyGenerator generator =
                KeyGenerator.getInstance(KeyProperties.KEY_ALGORITHM_AES, "AndroidKeyStore");
        generator.init(new KeyGenParameterSpec.Builder(ALIAS,
                KeyProperties.PURPOSE_ENCRYPT | KeyProperties.PURPOSE_DECRYPT)
                .setBlockModes(KeyProperties.BLOCK_MODE_GCM)
                .setEncryptionPaddings(KeyProperties.ENCRYPTION_PADDING_NONE)
                .setKeySize(256)
                .build());
        return generator.generateKey();
    }

    private static byte[] seal(byte[] data) throws Exception {
        Cipher cipher = Cipher.getInstance("AES/GCM/NoPadding");
        cipher.init(Cipher.ENCRYPT_MODE, secretKey());
        byte[] iv = cipher.getIV();
        byte[] sealed = cipher.doFinal(data);
        byte[] out = new byte[1 + iv.length + sealed.length];
        out[0] = (byte) iv.length;
        System.arraycopy(iv, 0, out, 1, iv.length);
        System.arraycopy(sealed, 0, out, 1 + iv.length, sealed.length);
        return out;
    }

    /** Seals base64-encoded bytes; returns null when the Keystore refused. */
    public static String sealBase64(String base64) {
        try {
            byte[] data = Base64.decode(base64, Base64.NO_WRAP);
            return Base64.encodeToString(seal(data), Base64.NO_WRAP);
        } catch (Exception e) {
            return null;
        }
    }

    /** Opens base64-encoded sealed bytes; returns null when they are not ours or the format is bad. */
    public static String openBase64(String base64) {
        try {
            byte[] sealed = Base64.decode(base64, Base64.NO_WRAP);
            if (sealed.length < 2) {
                return null;
            }
            int ivLength = sealed[0] & 0xFF;
            if (ivLength < 12 || sealed.length < 1 + ivLength + 16) {
                return null;
            }
            byte[] iv = new byte[ivLength];
            System.arraycopy(sealed, 1, iv, 0, ivLength);
            Cipher cipher = Cipher.getInstance("AES/GCM/NoPadding");
            cipher.init(Cipher.DECRYPT_MODE, secretKey(),
                    new GCMParameterSpec(128, iv));
            byte[] plain = cipher.doFinal(sealed, 1 + ivLength,
                    sealed.length - 1 - ivLength);
            return Base64.encodeToString(plain, Base64.NO_WRAP);
        } catch (Exception e) {
            return null;
        }
    }
}
