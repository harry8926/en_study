# English Practice license issuer

This Visual Studio 2010 x64 console project issues perpetual offline licenses for English Practice. Build it with the solution or run `build.cmd` here. Keep this folder and the private key on the issuer's computer.

For encrypted Windows models, follow the [model request and issue-models workflow](../README.md#optional-encryption-for-windows-models). An installation ID alone is insufficient for those builds.

## Issue a license

1. Ask the user to click **Trial** in the sidebar and then **Copy ID**.
2. On the issuer computer, open a command prompt in this folder. Use the private key that matches the public header compiled into the user's application. In this example the key is on a protected drive.
3. Replace the example ID with the user's 32 uppercase hexadecimal characters. Choose a new output filename.

```bat
EnglishKeygen.exe issue "E:\Issuer\issuer.key" 0123456789ABCDEF0123456789ABCDEF "C:\Orders\order-42.lic"
```

4. Give the user only the .lic file. They can transfer it offline and import it from **Trial → Open license file**.

The command refuses to overwrite an existing file. Make sure the destination folder exists. Record the ID and order separately if you need to reissue licenses. The file signs the product, license version, perpetual entitlement and installation ID. It contains no customer name.

## Create a new issuer for a new build

The supplied app already has a matching issuer. Use this only to start a new signing identity. Creating a new key does not authorize licenses for old binaries.

```bat
EnglishKeygen.exe init "E:\Issuer\new-issuer.key" "E:\Issuer\new-public.h"
```

Keep a protected backup of both files. Copy the new public header to `../client/src/licensing/issuer_public.h`, then rebuild the application and installer. New builds containing only the new public key will reject licenses issued under the old key.

The private key is an unencrypted Windows PRIVATEKEYBLOB. Restrict its file permissions and keep it on encrypted offline storage. Anyone holding it can sign licenses. Exclude it from source control, the app directory, support bundles and installers. There is no network license service or remote revocation.
