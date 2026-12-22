# English Practice license issuer

This Visual Studio 2010 x64 project issues perpetual offline licenses for English Practice. Build it with the solution or run `build.cmd` here. Keep this folder and the private key on the issuer's computer.

## License issuer window

Launch `EnglishKeygen.exe` without arguments. The command-line forms below remain available.

1. Choose **Issue a license** and select the issuer's private key. The window looks for `../issuer.key` relative to the executable.
2. Paste the 32-character installation ID from the Windows or Android client. Choose one or more languages. English is initially selected.
3. Choose a new output path with **Save as** and click **Create license**. Send only the resulting `.lic` to the user.

For an encrypted English installation, choose **Issue with encrypted model keys** and select the Windows device request and matching model bundle. Include English. The request supplies the installation ID.

**Initialize a new issuer** creates a new key and public header after confirmation. Use this only when setting up a new signing identity. Existing files are never overwritten.

## Language licenses for Windows and Android

Issue **one signed file per installation**. The language list is part of the signature. Importing another valid file replaces the previous selection. To add Chinese to an existing English license, issue a new file for the same ID with `en,ch`.

| Practice access | Final argument |
| --- | --- |
| English | `en` |
| Russian | `ru` |
| Mandarin Chinese | `ch` |
| English and Russian | `en,ru` |
| English and Mandarin Chinese | `en,ch` |
| Russian and Mandarin Chinese | `ru,ch` |
| All three | `en,ru,ch` |

Use commas without spaces. The issuer also accepts `zh` for Chinese. Omitting the list grants all three languages. Unknown, empty and duplicate entries are rejected.

1. Copy the installation ID from **Windows → Manage license → Copy ID** or **Android → Practice license → Copy ID**. The same person's Windows PC and phone have different IDs.
2. Run one of these examples from the issuer's `english` folder. Replace the sample ID, protect the issuer key and choose a new output filename.

```bat
set "ID=0123456789ABCDEF0123456789ABCDEF"
keygen\EnglishKeygen.exe issue issuer.key %ID% russian.lic ru
keygen\EnglishKeygen.exe issue issuer.key %ID% english-chinese.lic en,ch
keygen\EnglishKeygen.exe issue issuer.key %ID% all.lic en,ru,ch
```

3. Send only the requested `.lic` file. On Windows choose **Open license file**, then **Back to languages**. On Android choose **Practice license → Open license**. Windows labels unavailable languages **Locked** and opens activation when one is selected. Android lists the licensed languages only.

The ordinary trial includes all three languages for 30 days. Activating during the trial immediately applies the purchased selection. The Windows test room requires English. Android licenses cover Study and Family Album. Notes, alarms and voice commands stay available independently. Older Windows licenses grant all languages on updated Windows clients. Update both clients before issuing new licenses. Android requires the new plain license format.

For Windows with encrypted English models, use `issue-models` when granting English. For example, to enable English and Russian, run the following command with the customer's request and the private pack key.

```bat
keygen\EnglishKeygen.exe issue-models issuer.key student.req E:\Issuer\pack01.key student.lic en,ru
```

For Russian or Chinese without English, use ordinary `issue` even on the encrypted installer. Those languages need no English model keys. See [encrypted model activation](../README.md#optional-encryption-for-windows-models).

The command refuses to overwrite an existing file. Make sure the destination folder exists. Record the ID and order separately if you need to reissue licenses. The file signs the product, license version, perpetual entitlement and installation ID. It contains no customer name.

## Create a new issuer for a new build

The supplied app already has a matching issuer. Use this only to start a new signing identity. Creating a new key does not authorize licenses for old binaries.

```bat
EnglishKeygen.exe init "E:\Issuer\new-issuer.key" "E:\Issuer\new-public.h"
```

Keep a protected backup of both files. Copy the new public header to `../client/src/licensing/issuer_public.h`, then rebuild the Windows application, installer and Android APK. Gradle extracts only the public key from that header. New builds containing only the new public key will reject licenses issued under the old key.

The private key is an unencrypted Windows PRIVATEKEYBLOB. Restrict its file permissions and keep it on encrypted offline storage. Anyone holding it can sign licenses. Exclude it from source control, the app directory, support bundles and installers. There is no network license service or remote revocation.
