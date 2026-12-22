# Offline face matcher

The [OpenCV YuNet detector](https://github.com/opencv/opencv_zoo/tree/main/models/face_detection_yunet) supplies five landmarks. The matcher aligns one face to 112 × 112 and compares [SFace](https://github.com/opencv/opencv_zoo/tree/main/models/face_recognition_sface) embeddings using cosine similarity. See the [OpenCV recognition guide](https://docs.opencv.org/4.x/d0/dd4/tutorial_dnn_face.html). This application uses 0.80 detection confidence and a 0.50 match cutoff. These are engineering defaults. Validate them on representative, authorized images before deployment.

The native server compiles the matcher into EnglishServer. The Node.js server uses a standalone executable. Its two standard-input lines are JPEG data URLs, with the second line empty only when validating enrollment. Exit codes 0, 1, 2 and 3 indicate success, mismatch, unusable portrait and engine failure respectively.

Rebuild the Node.js helper from the source checkout in this directory.

```sh
g++ -std=c++11 -O2 -DFACE_CLI matcher.cpp -L. -lonnxruntime -Wl,-rpath,'$ORIGIN' -o face-match
```

From an x64 Visual Studio developer command prompt, use the following command.

```bat
cl /EHsc /O2 /MT /DFACE_CLI matcher.cpp /Fe:face-match.exe
```

The two model digests in SHA256SUMS match the OpenCV Zoo Git LFS pointers. The runtime binaries come from the shared desktop SDK. JPEG decoding uses [stb_image](https://github.com/nothings/stb). License texts are included alongside the models.

For optional integration tests, set FACE_FIXTURES to a private directory containing files named sample0 through sample4. Each file contains a single JPEG data URL. Use two different encodings of one authorized subject, a different subject, a blank frame and a two-person frame, in order. Never commit student photographs.
