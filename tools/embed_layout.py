from pathlib import Path
src=Path(__file__).resolve().parents[1]/"src"
code=(src/"layout_runtime.hpp").read_text()
assert ')NOVA_LAYOUT"' not in code
(src/"layout_embedded.inc").write_text('R"NOVA_LAYOUT('+code.replace('#pragma once\n','',1)+')NOVA_LAYOUT"\n')
