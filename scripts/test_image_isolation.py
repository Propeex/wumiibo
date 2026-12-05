#!/usr/bin/env python3
"""Enforce the image maintenance isolation and exact unchanged sysmodule policy."""
from pathlib import Path
base=Path("wumiibohelper/source")
uses=[str(p.relative_to(base)) for p in base.rglob("*.cpp") if "Images::Sync(" in p.read_text()]
assert uses==["States/Download.cpp"],uses
s=(base/"States/Download.cpp").read_text()
assert "self.m_images?(Utils::Images::Sync(" in s
assert "if(m_recovery)" in s and "self.m_installing?Utils::Updates::ApplyProgram" in s
print("Image maintenance isolated to the explicit optional action")
