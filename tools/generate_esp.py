# SPDX-License-Identifier: GPL-3.0-or-later
"""Generate the ESL-flagged Form Version 44 Saturalia.esp plugin for the
Grand Finale (Part 12 of the 12 Mods of Christmas):
  - 3 Playable Festive Relics (ARMO: 0x801..0x803)
  - 3 Original Festive Lore Books (BOOK: 0x804..0x806)
  - 6 Collectible Saturalia Keepsakes (MISC: 0x807..0x80C)
  - 3 Blacksmith Forge Replica Recipes (COBJ: 0x811..0x813)

Usage:
    python tools/generate_esp.py
"""

from __future__ import annotations

import struct
import sys
from pathlib import Path
from typing import Iterable

ROOT = Path(__file__).resolve().parent.parent
ESP_PATH = ROOT / "assets" / "Saturalia.esp"

# Verified Skyrim.esm FormIDs
FORM_FORGE_KW = 0x00088105
FORM_INGOT_GOLD = 0x0005AD9E
FORM_INGOT_SILVER = 0x0005ACE3
FORM_FROST_SALTS = 0x0003AD5F
FORM_LEATHER_STRIPS = 0x000800E4

PLUGIN_MASK = 0x01000000
FORM_WREATH = PLUGIN_MASK | 0x801
FORM_MANTLE = PLUGIN_MASK | 0x802
FORM_SIGNET = PLUGIN_MASK | 0x803

FORM_BOOK_TWELVE = PLUGIN_MASK | 0x804
FORM_BOOK_ALMANAC = PLUGIN_MASK | 0x805
FORM_BOOK_LEDGER = PLUGIN_MASK | 0x806

FORM_MISC_PEAR = PLUGIN_MASK | 0x807
FORM_MISC_SNOWBERRY = PLUGIN_MASK | 0x808
FORM_MISC_SKEEVER = PLUGIN_MASK | 0x809
FORM_MISC_TROLL = PLUGIN_MASK | 0x80A
FORM_MISC_SEPTIMS = PLUGIN_MASK | 0x80B
FORM_MISC_LANTERN = PLUGIN_MASK | 0x80C

BOOK_TWELVE = (
    "<p align='center'><font face='$HandwrittenFont' size='24'>"
    "<b>The Twelve Days of Saturalia</b><br/>"
    "<i>A Whiterun Hearthside Carol</i></font></p>"
    "<p align='left'><font face='$HandwrittenFont' size='18'>"
    "On the first day of Saturalia, the Nine bestowed on me:<br/>"
    "A Snow-Pear in a Whiterun tree!<br/><br/>"
    "Two Snowberry tins, three silver skeevers,<br/>"
    "Four painted frost-trolls, five golden septims,<br/>"
    "Six starlight lanterns, seven tales of Evening Star,<br/>"
    "Eight logs a-crackling, nine holds a-singing,<br/>"
    "Ten bards a-strumming, eleven horns of spiced mead,<br/>"
    "Twelve flakes a-drifting down the mountain lee!<br/><br/>"
    "Raise every tankard beneath the snow-lit bough —<br/>"
    "Happy Saturalia, traveler, now and evermore!"
    "</font></p>"
)

BOOK_ALMANAC = (
    "<p align='center'><font face='$HandwrittenFont' size='24'>"
    "<b>Almanac of Evening Star</b><br/>"
    "<i>Traditions Across the Nine Holds</i></font></p>"
    "<p align='left'><font face='$HandwrittenFont' size='18'>"
    "In Whiterun, families hang carved golden snow-pears beside the Gildergreen and trade warm spiced cider "
    "until the northern sky glows pale green.<br/><br/>"
    "In Solitude, velvet mantles line the Blue Palace courtyard while brass horns ring out past midnight. "
    "Even Windhelm sets down old grudges beside Candlehearth Hall's roaring fire long enough to share salt bread.<br/><br/>"
    "From Dawnstar's harbor lanterns to Riften's snowy canals, Evening Star reminds every Nord, Mer, Khajiit, "
    "and Argonian that light kept together outlasts the longest winter."
    "</font></p>"
)

BOOK_LEDGER = (
    "<p align='center'><font face='$HandwrittenFont' size='24'>"
    "<b>The Ledger of Twelve Miracles</b><br/>"
    "<i>Keepsake of the Midwinter Workshop</i></font></p>"
    "<p align='left'><font face='$HandwrittenFont' size='18'>"
    "Twelve small crafts were forged beside a winter hearth, each made to keep Skyrim bright:<br/><br/>"
    "I. Swift paths through loose stone.<br/>"
    "II. Quiet judgment in crowded minds.<br/>"
    "III. Clean hands when painting the frame.<br/>"
    "IV. Instant memory of every bone and branch.<br/>"
    "V. Wise counsel tuned to valley and hall.<br/>"
    "VI. Safe keeping of every chronicle saved.<br/>"
    "VII. Clear eyes upon every stuttered step.<br/>"
    "VIII. Old lessons restored for newer seasons.<br/>"
    "IX. Obsidian-gold mail that turns bards' tongues.<br/>"
    "X. Warmth beside the hearth against the storm.<br/>"
    "XI. Pilgrims walking beneath living stars.<br/>"
    "XII. Still voices rising above the Seven Thousand Steps.<br/><br/>"
    "And crowning them all: a Snow-Pear in a Whiterun tree."
    "</font></p>"
)


def _zstr(text: str) -> bytes:
    return text.encode("utf-8") + b"\x00"


def _sub(sig: bytes, payload: bytes) -> bytes:
    return struct.pack("<4sH", sig, len(payload)) + payload


def _rec(sig: bytes, form_id: int, subrecords: Iterable[bytes], flags: int = 0) -> bytes:
    payload = b"".join(subrecords)
    return struct.pack("<4sIIIIHH", sig, len(payload), flags, form_id, 0, 44, 0) + payload


def _grup(label: bytes, records: Iterable[bytes]) -> bytes:
    body = b"".join(records)
    return struct.pack("<4sI4sIII", b"GRUP", 24 + len(body), label, 0, 0, 0) + body


def build_esp() -> Path:
    obnd_zero = b"\x00" * 12

    armo_records = [
        _rec(
            b"ARMO",
            FORM_WREATH,
            [
                _sub(b"EDID", _zstr("SATR_WreathPearTree")),
                _sub(b"OBND", obnd_zero),
                _sub(b"FULL", _zstr("Saturalia Wreath of the Pear Tree")),
                _sub(b"DESC", _zstr("The twelfth and brightest gift of Saturalia — crowned in winter gold and ruby berry.")),
                _sub(b"BOD2", struct.pack("<II", 1 << 12, 2)),  # Circlet, Clothing
                _sub(b"DATA", struct.pack("<if", 900, 1.0)),
                _sub(b"DNAM", struct.pack("<I", 0)),
            ],
        ),
        _rec(
            b"ARMO",
            FORM_MANTLE,
            [
                _sub(b"EDID", _zstr("SATR_MantleOldSaturalia")),
                _sub(b"OBND", obnd_zero),
                _sub(b"FULL", _zstr("Mantle of Old Saturalia")),
                _sub(b"DESC", _zstr("Rich crimson-and-gold midwinter regalia woven for fireside feasts and tavern songs.")),
                _sub(b"BOD2", struct.pack("<II", 1 << 2, 2)),  # Body, Clothing
                _sub(b"DATA", struct.pack("<if", 1200, 2.0)),
                _sub(b"DNAM", struct.pack("<I", 0)),
            ],
        ),
        _rec(
            b"ARMO",
            FORM_SIGNET,
            [
                _sub(b"EDID", _zstr("SATR_StarlightSignet")),
                _sub(b"OBND", obnd_zero),
                _sub(b"FULL", _zstr("Starlight Signet of Evening Star")),
                _sub(b"DESC", _zstr("A festive diamond band catching every hearth spark on the longest night of the year.")),
                _sub(b"BOD2", struct.pack("<II", 1 << 6, 2)),  # Ring, Clothing
                _sub(b"DATA", struct.pack("<if", 750, 0.3)),
                _sub(b"DNAM", struct.pack("<I", 0)),
            ],
        ),
    ]

    book_records = [
        _rec(
            b"BOOK",
            FORM_BOOK_TWELVE,
            [
                _sub(b"EDID", _zstr("SATR_BookTwelveDays")),
                _sub(b"OBND", obnd_zero),
                _sub(b"FULL", _zstr("The Twelve Days of Saturalia")),
                _sub(b"DESC", _zstr(BOOK_TWELVE)),
                _sub(b"DATA", struct.pack("<BBHiIf", 0, 0, 0, -1, 150, 1.0)),
                _sub(b"CNAM", b"\x00"),
            ],
        ),
        _rec(
            b"BOOK",
            FORM_BOOK_ALMANAC,
            [
                _sub(b"EDID", _zstr("SATR_BookAlmanacEveningStar")),
                _sub(b"OBND", obnd_zero),
                _sub(b"FULL", _zstr("Almanac of Evening Star")),
                _sub(b"DESC", _zstr(BOOK_ALMANAC)),
                _sub(b"DATA", struct.pack("<BBHiIf", 0, 0, 0, -1, 120, 1.0)),
                _sub(b"CNAM", b"\x00"),
            ],
        ),
        _rec(
            b"BOOK",
            FORM_BOOK_LEDGER,
            [
                _sub(b"EDID", _zstr("SATR_BookLedgerTwelveMiracles")),
                _sub(b"OBND", obnd_zero),
                _sub(b"FULL", _zstr("The Ledger of Twelve Miracles")),
                _sub(b"DESC", _zstr(BOOK_LEDGER)),
                _sub(b"DATA", struct.pack("<BBHiIf", 0, 0, 0, -1, 200, 1.0)),
                _sub(b"CNAM", b"\x00"),
            ],
        ),
    ]

    misc_specs = [
        (FORM_MISC_PEAR, "SATR_GoldenSnowPear", "Golden Snow-Pear Keepsake", 250, 0.5),
        (FORM_MISC_SNOWBERRY, "SATR_SnowberryTin", "Snowberry Hearth-Tin", 120, 0.4),
        (FORM_MISC_SKEEVER, "SATR_SilverSkeever", "Carved Silver Skeever", 180, 0.6),
        (FORM_MISC_TROLL, "SATR_FrostTrollFigurine", "Painted Frost-Troll Figurine", 160, 0.5),
        (FORM_MISC_SEPTIMS, "SATR_FiveGoldenSeptims", "Five Golden Septims Pouch", 300, 0.2),
        (FORM_MISC_LANTERN, "SATR_SovngardeStarLantern", "Sovngarde Star-Lantern", 220, 1.0),
    ]
    misc_records = [
        _rec(
            b"MISC",
            fid,
            [
                _sub(b"EDID", _zstr(edid)),
                _sub(b"OBND", obnd_zero),
                _sub(b"FULL", _zstr(name)),
                _sub(b"DATA", struct.pack("<if", value, weight)),
            ],
        )
        for fid, edid, name, value, weight in misc_specs
    ]

    cobj_specs = [
        (PLUGIN_MASK | 0x811, "SATR_RecipeWreath", FORM_WREATH, [(FORM_INGOT_GOLD, 2), (FORM_FROST_SALTS, 1)]),
        (PLUGIN_MASK | 0x812, "SATR_RecipeMantle", FORM_MANTLE, [(FORM_INGOT_GOLD, 1), (FORM_LEATHER_STRIPS, 3)]),
        (PLUGIN_MASK | 0x813, "SATR_RecipeSignet", FORM_SIGNET, [(FORM_INGOT_SILVER, 2), (FORM_FROST_SALTS, 1)]),
    ]
    cobj_records = []
    for fid, edid, created, items in cobj_specs:
        subs = [_sub(b"EDID", _zstr(edid)), _sub(b"COCT", struct.pack("<I", len(items)))]
        for item_fid, qty in items:
            subs.append(_sub(b"CNTO", struct.pack("<Ii", item_fid, qty)))
        subs.extend(
            [
                _sub(b"CNAM", struct.pack("<I", created)),
                _sub(b"BNAM", struct.pack("<I", FORM_FORGE_KW)),
                _sub(b"NAM1", struct.pack("<H", 1)),
            ]
        )
        cobj_records.append(_rec(b"COBJ", fid, subs))

    groups = [
        _grup(b"ARMO", armo_records),
        _grup(b"BOOK", book_records),
        _grup(b"MISC", misc_records),
        _grup(b"COBJ", cobj_records),
    ]
    num_records = len(groups) + len(armo_records) + len(book_records) + len(misc_records) + len(cobj_records)

    tes4 = _rec(
        b"TES4",
        0,
        [
            _sub(b"HEDR", struct.pack("<fII", 1.70, num_records, 0x00000820)),
            _sub(b"CNAM", _zstr("Saturalia Contributors")),
            _sub(b"SNAM", _zstr("The Twelve Gifts of Saturalia - Part 12 Grand Finale.")),
            _sub(b"MAST", _zstr("Skyrim.esm")),
            _sub(b"DATA", struct.pack("<Q", 0)),
        ],
        flags=0x00000200,
    )

    data = tes4 + b"".join(groups)
    ESP_PATH.parent.mkdir(parents=True, exist_ok=True)
    ESP_PATH.write_bytes(data)
    print(f"[Saturalia] Wrote {ESP_PATH} ({len(data):,} bytes, {num_records} HEDR records+groups)")
    return ESP_PATH


def verify_esp(path: Path) -> None:
    raw = path.read_bytes()
    pos = 0
    sig, dsz, flags, fid, _, fver, _ = struct.unpack_from("<4sIIIIHH", raw, pos)
    assert sig == b"TES4" and (flags & 0x0200) and fver == 44 and fid == 0
    pos += 24
    end = pos + dsz
    hedr_ver = 0.0
    hedr_count = 0
    masters = []
    while pos < end:
        ssig, ssz = struct.unpack_from("<4sH", raw, pos)
        pos += 6
        spay = raw[pos : pos + ssz]
        pos += ssz
        if ssig == b"HEDR":
            hedr_ver, hedr_count, _ = struct.unpack("<fII", spay)
        elif ssig == b"MAST":
            masters.append(spay.rstrip(b"\x00").decode("utf-8"))
    assert abs(hedr_ver - 1.70) < 1e-4 and masters == ["Skyrim.esm"]

    groups = []
    records = 0
    while pos < len(raw):
        gsig, gsz, glabel, gtype, _, _ = struct.unpack_from("<4sI4sIII", raw, pos)
        assert gsig == b"GRUP" and gtype == 0
        groups.append(glabel.decode("ascii"))
        gend = pos + gsz
        pos += 24
        while pos < gend:
            rsig, rsz, _, rfid, _, rfver, _ = struct.unpack_from("<4sIIIIHH", raw, pos)
            assert rfver == 44 and (rfid >> 24) == 0x01 and 0x800 <= (rfid & 0xFFF) <= 0xFFF
            pos += 24
            rend = pos + rsz
            while pos < rend:
                ssig, ssz = struct.unpack_from("<4sH", raw, pos)
                pos += 6
                spay = raw[pos : pos + ssz]
                pos += ssz
                if rsig == b"BOOK" and ssig == b"DATA":
                    assert ssz == 16
                if rsig == b"MISC" and ssig == b"DATA":
                    assert ssz == 8
                if rsig == b"COBJ" and ssig == b"BNAM":
                    (bnam,) = struct.unpack("<I", spay)
                    assert bnam == FORM_FORGE_KW
            assert pos == rend
            records += 1
        assert pos == gend
    assert pos == len(raw) and groups == ["ARMO", "BOOK", "MISC", "COBJ"] and records == 15 and hedr_count == 19
    print(f"[Saturalia] Verified {path.name}: ESL, FV44, HEDR 1.70, 4 GRUPs, 15 records, 0 trailing bytes.")


def main() -> int:
    verify_esp(build_esp())
    return 0


if __name__ == "__main__":
    sys.exit(main())
