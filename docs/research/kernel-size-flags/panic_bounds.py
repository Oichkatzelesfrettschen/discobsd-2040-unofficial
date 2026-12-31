# Copyright (c) 2026 GizmoBSD
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions are met:
# 1. Redistributions of source code must retain the above copyright notice,
#    this list of conditions and the following disclaimer.
# 2. Redistributions in binary form must reproduce the above copyright notice,
#    this list of conditions and the following disclaimer in the documentation
#    and/or other materials provided with the distribution.
# 3. Neither the name of the copyright holder nor the names of its contributors
#    may be used to endorse or promote products derived from this software
#    without specific prior written permission.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
# AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
# IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
# ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
# LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
# CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
# SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
# INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
# CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
# ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
# POSSIBILITY OF SUCH DAMAGE.
"""Stack bounds of the panic path: panic_bounds.py BUILD_DIR...

BUILD_DIR is a kernel compile directory built as stack-chain.sh builds it.
Each line gives the bytes on the panic stack of panic(), of a kernel fault
with its register report (arm_fault() below the 32-byte frame copy) and of
the forced flash checkpoint without its failure message, or "none" for a
kernel without FLASH_ROOT_FTL. A kernel without the
panel starts up to FRAME_SPAN (256) bytes below the top of its u-area stack.
"""

import json
import re
import sys
import tempfile
from pathlib import Path

import stack_chain as sc

MODEL = Path(__file__).with_name("stack-model.json")
FTL = re.compile(r"^options\s+FLASH_ROOT_FTL\b", re.MULTILINE)


def chain(build, name, entry, pushed, cuts):
    model = json.loads(MODEL.read_text(encoding="utf-8"))
    panic = next(root for root in sc.select(dict(model), build.name)["roots"]
                 if root["name"] == "panic")
    above = panic["pushed"] - 8
    model["roots"].append({"name": name, "entry": entry, "stack": panic["stack"],
                           "role": "separate", "pushed": pushed + above})
    model["cuts"] = model.get("cuts", []) + [
        {"caller": caller, "callee": callee, "reason": "not on this path"}
        for caller, callee in cuts]
    with tempfile.TemporaryDirectory() as temporary:
        path = Path(temporary) / "model.json"
        path.write_text(json.dumps(model), encoding="utf-8")
        result = sc.run(path, build, "arm-none-eabi-objdump", (), (), build.name)
    return next(root["bytes"] for root in result["roots"] if root["name"] == name)


def main():
    for argument in sys.argv[1:]:
        build = Path(argument).resolve()
        report = chain(build, "report", "arm_fault", 32,
                       (("arm_fault", "psignal"), ("arm_fault", "userret")))
        panic = chain(build, "plain", "panic_body", 8, ())
        checkpoint = "none"
        if FTL.search((build / "Config").read_text(encoding="utf-8")):
            checkpoint = chain(build, "checkpoint", "fl_panic_checkpoint", 16,
                               (("fl_panic_checkpoint", "printf"),))
        print(f"{build.name} panic={panic} fault_report={report} "
              f"checkpoint={checkpoint} of 2048")


if __name__ == "__main__":
    main()
