"""Prepare the three community Piper archives for Sherpa ONNX 1.12.20."""
from pathlib import Path
import hashlib
import json
import sys
import zipfile
import tempfile
import onnx
from onnxruntime.quantization import QuantType, quantize_dynamic

# Rotem12/piper-voices release russian-voices-2026-09-15-r2
archives = {
    "kat580": "4ad75308d6c37d66c0972f2eac252094288109d22e65d2f7b3ba1f6fdc95b00e",
    "nara426": "fac8e4006437de2ee968c6b9e24bc7c52fde577bf54ea819ad71ac5c53912308",
    "sova200": "cca412c5e06e05292209229ea422ce2bd0d3f9fbdcb7e59c7851f1b0d4e78681",
}
root = Path(__file__).resolve().parents[2] / "coredata/ru"
for name, digest in archives.items():
    base = "ru_RU-" + name + "-medium"
    archive = Path(sys.argv[1]) / (base + ".zip")
    if hashlib.sha256(archive.read_bytes()).hexdigest() != digest:
        raise ValueError("Unexpected checksum for " + base)
    target = root / name
    target.mkdir(exist_ok=True)
    with zipfile.ZipFile(archive) as z:
        cfg = json.loads(z.read("./" + base + ".onnx.json"))
        assert cfg["num_speakers"] == 1 and cfg["espeak"]["voice"] == "ru"
        assert cfg["audio"]["sample_rate"] == 22050
        model = onnx.load_model_from_string(z.read("./" + base + ".onnx"))
        for file in ("LICENSE.txt", "NOTICE.md"):
            (target / file).write_bytes(z.read("./" + file))
    mapping = cfg["phoneme_id_map"]
    assert all(len(v) == 1 for v in mapping.values())
    # Sherpa reads one Unicode code point per eSpeak symbol. Compound
    # English diphthongs in the Piper sidecars are emitted as separate phones.
    (target / "tokens.txt").write_text("".join(f"{key} {ids[0]}\n" for key,ids in mapping.items() if len(key)==1), encoding="utf-8")
    onnx.helper.set_model_props(model, dict(model_type="vits",comment="piper",language="Russian",
        voice="ru",has_espeak="1",n_speakers="1",sample_rate="22050"))
    with tempfile.TemporaryDirectory() as tmp:
        source = str(Path(tmp) / "source.onnx")
        onnx.save(model, source)
        quantize_dynamic(source, str(target / "model.onnx"), weight_type=QuantType.QUInt8, op_types_to_quantize=["Conv"])
    onnx.checker.check_model(str(target / "model.onnx"))
    (target / "MODEL_CARD").write_text(base+"\nConverted to Sherpa ONNX format and quantized to uint8. See NOTICE.md and LICENSE.txt.\n")
