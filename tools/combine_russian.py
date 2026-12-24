"""Build the two-voice Russian Piper graph from extracted Sherpa int8 packs."""
from pathlib import Path
import sys
import shutil
import onnx
from onnx import helper, TensorProto

root = Path(sys.argv[1])
dest = Path(__file__).resolve().parents[2] / "coredata/ru/multi"
dest.mkdir(parents=True, exist_ok=True)
voices = []
for name in ("dmitri", "denis"):
    pack = root / ("vits-piper-ru_RU-" + name + "-medium-int8")
    model = onnx.load(next(pack.glob("*.onnx")))
    if voices and (pack/"tokens.txt").read_bytes() != (dest/"tokens.txt").read_bytes():
        raise ValueError("Piper token maps must match")
    shutil.copyfile(pack/"tokens.txt", dest/"tokens.txt")
    shutil.copyfile(pack/"MODEL_CARD", dest/(name + ".md"))
    voices.append(model)
inputs = list(voices[0].graph.input)
inputs.append(helper.make_tensor_value_info("sid", TensorProto.INT64, [1]))
output = helper.make_tensor_value_info("audio", TensorProto.FLOAT, [1, 1, None])
for model in voices:
    # Each If branch captures the common phoneme inputs from the parent.
    del model.graph.input[:]
graph = helper.make_graph([
    helper.make_node("Cast", ["sid"], ["second"], to=TensorProto.BOOL),
    helper.make_node("If", ["second"], ["audio"], then_branch=voices[1].graph,
                     else_branch=voices[0].graph)
], "RussianPiper", inputs, [output])
merged = voices[0]
merged.graph.CopyFrom(graph)
for prop in merged.metadata_props:
    if prop.key == "n_speakers":
        prop.value = "2"
onnx.checker.check_model(merged)
onnx.save(merged, dest/"model.onnx")
