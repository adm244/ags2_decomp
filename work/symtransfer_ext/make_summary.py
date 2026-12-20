#!/usr/bin/env python3
"""Write /workspace/work/symtransfer_ext/SUMMARY.md from the three final reports."""
import json, os
from collections import Counter

ROOT = "/workspace"
VER = [("207", "2.07", "ags207"), ("220", "2.20", "ags220"), ("250", "2.50", "ags250")]
L = []
L.append("# Verified symbol transfer: 2.07 / 2.20 / 2.50 (from the 2.06 resolved list)")
L.append("")
L.append("Outputs:")
L.append("")
L.append("- ags2_decomp/ags207/orig/ac_symbols.txt + ac_symbols_report.json")
L.append("- ags2_decomp/ags220/orig/ac_symbols.txt + ac_symbols_report.json")
L.append("- ags2_decomp/ags250/orig/ac_symbols.txt + ac_symbols_report.json")
L.append("")
L.append("Tooling: work/symtransfer_ext/build_stream.py (resynchronised disassembly),")
L.append("xfer.py (transfer + provenance), finalize.py (boundary correction + final")
L.append("reports), verify_final.py (independent checks). Intermediates and logs in")
L.append("work/symtransfer_ext/.")
L.append("")
L.append("## Method (what makes this different from tools/symtransfer.py)")
L.append("")
L.append("1. **Resynchronised target disassembly.** objdump's linear sweep of .text")
L.append("   misses 34/95 (2.07), 56/153 (2.20) and 95/243 (2.50) of the measured export")
L.append("   function starts, because data (string literals) sits inside .text.")
L.append("   build_stream.py walks from the measured export addresses and expands with")
L.append("   every direct call target, then merges with the linear sweep.")
L.append("2. **Export anchors.** For every base symbol that starts at a base script-export")
L.append("   address, the target export table gives the address of the same export in the")
L.append("   target (research/export_chain.json). Identity comes from the registration")
L.append("   table, not from code similarity; the end comes from the matched window when it")
L.append("   is identical, otherwise from the end rule.")
L.append("3. **Exact transfer** of the normalised instruction sequence, with duplicate")
L.append("   occurrences disambiguated by monotonic bounds between resolved neighbours and")
L.append("   by order-preserving assignment inside an anchored interval.")
L.append("4. **Fuzzy transfer** only at known function starts inside those bounds: similarity")
L.append("   >= 0.85 (margin >= 0.03 or unique candidate), or >= 0.80 with margin >= 0.10;")
L.append("   the end is the ret that maximises similarity.")
L.append("5. **End rule** for exports with no transferred body: last ret before the next")
L.append("   function prologue (55 89 e5). Validated 588/614 = 95.8% on the 2.06 base list.")
L.append("6. **Boundary post-fix:** a transferred boundary whose end instruction is not")
L.append("   ret/jmp/call (the base record stopped mid-function) is re-derived with the end")
L.append("   rule when the corrected end lands on a ret/jmp.")
L.append("7. **Name rules:** a base name that contradicts its export anchor is dropped")
L.append("   (1 case, RunDialog); a target export whose address already carries a different")
L.append("   transferred name gets the export name added as an alias on the same range")
L.append("   (18 / 1 / 1 cases); names equal to an export name but at a different address are")
L.append("   reported as homonyms and kept.")
L.append("")
L.append("## Results per version")
L.append("")
L.append("| version | before entries | after entries (distinct starts) | before export fns with a symbol | after export fns with symbol at measured address | exact | fuzzy | export alias | export boundary-only | unresolved |")
L.append("|---|---|---|---|---|---|---|---|---|---|")
for key, ver, d in VER:
    r = json.load(open("%s/ags2_decomp/%s/orig/ac_symbols_report.json" % (ROOT, d)))
    c = r["counts"]
    b, a = c["before"], c["after"]
    L.append("| %s | %d (%d starts) | %d (%d starts) | %d/%d | %d/%d | %d | %d | %d | %d | %d |"
             % (ver, b["entries"], b["distinct_starts"], a["entries"], a["distinct_starts"],
                b["export_functions_with_symbol_at_measured_address"], b["export_functions_total"],
                a["export_functions_with_symbol_at_measured_address"], a["export_functions_total"],
                c["transferred_exact"], c["transferred_fuzzy"], c["export_aliases"],
                c["export_boundary_only"], c["unresolved_base_groups"]))
L.append("")
L.append("exact = transferred with an identical normalised instruction sequence (method exact,")
L.append("exact-monotonic, exact-order, export-anchor-exact). fuzzy = transferred with similarity")
L.append("below 1 (method fuzzy or export-anchor-fuzzy); its quality is in the JSON report.")
L.append("export alias = the export name added on a range already carrying a transferred name.")
L.append("export boundary-only = export start measured from the registration table, no transferred")
L.append("body, end from the end rule.")
L.append("")
for key, ver, d in VER:
    r = json.load(open("%s/ags2_decomp/%s/orig/ac_symbols_report.json" % (ROOT, d)))
    c = r["counts"]
    es = r["entries"]
    cats = Counter()
    for x in r["exports"]:
        a = int(x["address"], 16)
        at = [e for e in es if e["start"] == a and e["name"] == x["name"]]
        if x["status"] == "export-boundary":
            cats["boundary-only"] += 1
        elif at:
            e = at[0]
            k = "body-exact" if e["exact"] else "body-fuzzy"
            if e["kind"] == "export-alias":
                k += "/alias"
            cats[k] += 1
    L.append("### %s" % ver)
    L.append("")
    L.append("- entries: **%d** (%d distinct names), %d distinct starts" % (c["after"]["entries"],
             len({e["name"] for e in es}), c["after"]["distinct_starts"]))
    L.append("- method counts: " + json.dumps(c["entries_by_method"], sort_keys=True))
    L.append("- export evidence: %s (of %d export functions)" % (json.dumps(dict(sorted(cats.items())), sort_keys=True), c["after"]["export_functions_total"]))
    L.append("- boundary corrections (base record ended mid-function): %d" % c["boundary_corrections"])
    L.append("- mislabels dropped: " + json.dumps(r["mislabels_dropped"]))
    L.append("- homonyms kept (name also used by an export at another address): "
             + ", ".join("%s@%s" % (h["name"], h["start"]) for h in r["homonyms"]))
    L.append("- unresolved base names (%d): %s" % (len(r["unresolved"]),
             ", ".join("/".join(u["names"]) for u in r["unresolved"])))
    L.append("- exports with no transferred body (boundary-only, %d): %s"
             % (len(r["exports_without_body_evidence"]), ", ".join(r["exports_without_body_evidence"])))
    L.append("")
L.append("## Validation (verify_final.py)")
L.append("")
if os.path.exists(ROOT + "/work/symtransfer_ext/verify_final.json"):
    vf = json.load(open(ROOT + "/work/symtransfer_ext/verify_final.json"))
    for key, ver, d in VER:
        v = vf.get(ver)
        if v:
            L.append("- %s: %d entries, sorted=%s, overlaps=%d, export name+address present %d/%d, start-not-decoded=%d, end-not-ret/jmp/call=%d, exact spot-check %d/%d identical"
                     % (ver, v["entries"], v["sorted_by_start"], v["overlapping_starts"],
                        v["export_name_and_address_present"], v["export_fns"], v["start_not_decoded"],
                        v["end_not_ret_jmp_call"], v["exact_spotcheck_sampled"] - v["exact_spotcheck_mismatch"],
                        v["exact_spotcheck_sampled"]))
L.append("")
L.append("## Data (object) exports")
L.append("")
L.append("Object exports are .data addresses (or runtime pointers), not function boundaries, so")
L.append("they are not written into ac_symbols.txt; each report lists them under object_exports.")
L.append("2.07: 5 objects + character/player; 2.20: 6 objects + character/player;")
L.append("2.50: 6 objects + character/player (see research/export_chain.md).")
L.append("")
L.append("## Names dropped from the previous (unverified) lists")
L.append("")
L.append("- 2.07: none (the 293 names of the previous list are all present).")
L.append("- 2.20: 14 names the transfer could not re-establish: _display_at, do_movelist_move,")
L.append("  draw_button_background, draw_sprite_list, load_lzw, printtext, process_event,")
L.append("  run_text_script_2iparam, save_lzw, sort_out_walk_behinds, update_music_volume,")
L.append("  update_screen, walk_character, wbutt.")
L.append("- 2.50: 27 names the transfer could not re-establish (GetLanguageString, RoomStatus,")
L.append("  _display_at, dj_timer_handler, do_movelist_move, draw_button_background,")
L.append("  draw_sprite_list, find_next_enabled_cursor, freeall, get_graph_variable,")
L.append("  loadcompressed_allegro, main_loop_until, my_fade_from_range, offset_over_inv,")
L.append("  poll_mp3, printtext, process_event, save_lzw, set_graph_variable, setup_for_dialog,")
L.append("  sort_out_walk_behinds, stopmusic, update_music_volume, update_screen, vga256,")
L.append("  walk_character, wbutt).")
L.append("")
open(ROOT + "/work/symtransfer_ext/SUMMARY.md", "w").write("\n".join(L) + "\n")
print("wrote SUMMARY.md", len(L), "lines")
