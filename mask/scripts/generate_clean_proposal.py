import pptx
from pptx.util import Pt
from pptx.dml.color import RGBColor

COLOR_TEAL = RGBColor(0x00, 0xA0, 0x98)     # #00A098 Primary Teal
COLOR_DARK = RGBColor(0x4D, 0x4D, 0x4F)     # #4D4D4F Charcoal Text
COLOR_GRAY = RGBColor(0x8A, 0x8C, 0x8F)     # #8A8C8F Muted Gray Text
COLOR_WHITE = RGBColor(0xFF, 0xFF, 0xFF)    # White
COLOR_ROW_ALT = RGBColor(0xEE, 0xF8, 0xF7)  # Alternating table row background

FONT_FAMILY = "Century Gothic"

def set_para_text(p, text, font_size=Pt(14), bold=None, color=None):
    if len(p.runs) == 0:
        p.text = text
        r = p.runs[0]
    else:
        r = p.runs[0]
        r.text = text
        for extra_run in p.runs[1:]:
            extra_run.text = ""

    r.font.name = FONT_FAMILY
    if font_size:
        r.font.size = font_size
    if bold is not None:
        r.font.bold = bold
    if color is not None:
        r.font.color.rgb = color

def set_cell_text(cell, text, font_size=Pt(11), bold=False, color=COLOR_DARK, bg_color=None):
    cell.text = text
    p = cell.text_frame.paragraphs[0]
    if len(p.runs) > 0:
        r = p.runs[0]
        r.font.name = FONT_FAMILY
        r.font.size = font_size
        r.font.bold = bold
        r.font.color.rgb = color
    if bg_color:
        cell.fill.solid()
        cell.fill.fore_color.rgb = bg_color

def main():
    src_path = r"C:\Users\Admin\Downloads\Pattern_Matching_2D_3D_Vendor_Discussion.pptx"
    dst_path = r"C:\Users\Admin\Documents\PatternMatching\vision_GM_mask\Geometric_Pattern_Matching_2D_Proposal.pptx"
    dst_downloads = r"C:\Users\Admin\Downloads\Geometric_Pattern_Matching_2D_Proposal.pptx"

    prs = pptx.Presentation(src_path)

    # -----------------------------------------------------------------
    # SLIDE 1: Cover
    # -----------------------------------------------------------------
    s1 = prs.slides[0]
    set_para_text(s1.shapes[0].text_frame.paragraphs[0], 
                  "GEOMETRIC PATTERN MATCHING 2D", 
                  font_size=Pt(26), bold=False, color=COLOR_DARK)
    set_para_text(s1.shapes[1].text_frame.paragraphs[0], 
                  "Vendor discussion  |  Machine vision  |  October 2026", 
                  font_size=Pt(12), bold=False, color=COLOR_GRAY)

    # -----------------------------------------------------------------
    # SLIDE 2: Agenda
    # -----------------------------------------------------------------
    s2 = prs.slides[1]
    set_para_text(s2.shapes[2].text_frame.paragraphs[0], "Overview", font_size=Pt(18), color=COLOR_DARK)
    set_para_text(s2.shapes[5].text_frame.paragraphs[0], "2D pattern matching baseline", font_size=Pt(18), color=COLOR_DARK)
    set_para_text(s2.shapes[8].text_frame.paragraphs[0], "Next-gen vector matching engine", font_size=Pt(18), color=COLOR_DARK)
    set_para_text(s2.shapes[11].text_frame.paragraphs[0], "Delivery and partner scope", font_size=Pt(18), color=COLOR_DARK)
    set_para_text(s2.shapes[14].text_frame.paragraphs[0], "Machine vision use cases", font_size=Pt(18), color=COLOR_DARK)

    # -----------------------------------------------------------------
    # SLIDE 3: Overview - Crystal clear distinction: In-House Baseline vs Where Partner Comes In
    # -----------------------------------------------------------------
    s3 = prs.slides[2]
    sh3 = s3.shapes[1]
    p_s3 = sh3.text_frame.paragraphs
    set_para_text(p_s3[0], 
                  "We’re building a next-generation geometric pattern-matching engine for industrial machine vision. Our current 2D core runs in-house in C++; now we're looking for a partner to advance it to the next level.", 
                  font_size=Pt(14), bold=True, color=COLOR_TEAL)
    set_para_text(p_s3[1], "In-House Baseline: C++ engine running under 100 ms with rotation, multi-instance, and sub-pixel accuracy", font_size=Pt(13), color=COLOR_DARK)
    set_para_text(p_s3[2], "Where Partner Comes In — Pure Vector Matching: Move from pixel grid search to pure geometric vector matching", font_size=Pt(13), color=COLOR_DARK)
    set_para_text(p_s3[3], "Where Partner Comes In — Scale Invariance: Native 0.5× to 2.0× scale range without search slowdown", font_size=Pt(13), color=COLOR_DARK)
    set_para_text(p_s3[4], "Where Partner Comes In — Perspective & Tilt: Robust compensation for camera tilt and moderate part skew", font_size=Pt(13), color=COLOR_DARK)
    set_para_text(p_s3[5], "Where Partner Comes In — Occlusion & Speed: Reliable matching under 50%+ occlusion, targeting sub-50 ms", font_size=Pt(13), color=COLOR_DARK)

    # -----------------------------------------------------------------
    # SLIDE 4: Starting Point
    # -----------------------------------------------------------------
    s4 = prs.slides[3]
    p_def = s4.shapes[3].text_frame.paragraphs
    set_para_text(p_def[0], "Vector-based geometric matching", font_size=Pt(14), color=COLOR_DARK)
    set_para_text(p_def[1], "2D core already running in C++", font_size=Pt(14), color=COLOR_DARK)
    set_para_text(p_def[2], "Under 100 ms per image achieved in-house", font_size=Pt(14), color=COLOR_DARK)
    set_para_text(p_def[3], "Multi-instance with rotation and sub-pixel accuracy", font_size=Pt(14), color=COLOR_DARK)
    set_para_text(p_def[4], "Visual feature quality diagnostics (match confidence)", font_size=Pt(14), color=COLOR_DARK)

    p_agr = s4.shapes[6].text_frame.paragraphs
    set_para_text(p_agr[0], "Pure vector matching architecture (no pixel grid dependency)", font_size=Pt(14), color=COLOR_DARK)
    set_para_text(p_agr[1], "Wide scale range (0.5× to 2.0×) and perspective tilt limits", font_size=Pt(14), color=COLOR_DARK)
    set_para_text(p_agr[2], "Occlusion (50%+) and clutter tolerance targets", font_size=Pt(14), color=COLOR_DARK)
    set_para_text(p_agr[3], "Target speed (under 50 ms) on benchmark datasets", font_size=Pt(14), color=COLOR_DARK)
    set_para_text(p_agr[4], "Public C++ API, GUI integration, and Python bindings", font_size=Pt(14), color=COLOR_DARK)

    # -----------------------------------------------------------------
    # SLIDE 5: Section 02 Divider
    # -----------------------------------------------------------------
    s5 = prs.slides[4]
    set_para_text(s5.shapes[1].text_frame.paragraphs[0], "2D PATTERN MATCHING", font_size=Pt(28), color=COLOR_DARK)

    # -----------------------------------------------------------------
    # SLIDE 6: 2D Performance Targets
    # -----------------------------------------------------------------
    s6 = prs.slides[5]
    set_para_text(s6.shapes[0].text_frame.paragraphs[0], "2D PERFORMANCE TARGETS", font_size=Pt(24), color=COLOR_DARK)
    tbl6 = s6.shapes[1].table

    headers6 = ["Parameter", "Target", "Status", "Remarks"]
    for c, h in enumerate(headers6):
        set_cell_text(tbl6.cell(0, c), h, font_size=Pt(11), bold=True, color=COLOR_WHITE, bg_color=COLOR_TEAL)

    rows6_data = [
        ["Speed", "Under 50 ms per image", "Fixed", "Under 100 ms has been achieved (multiple image sizes)"],
        ["Matching basis", "Pure vector-based geometric", "Fixed", "Not pixel-wise comparison"],
        ["Instances", "Multiple per image", "Fixed", "Maximum count to be agreed"],
        ["Pose variation", "Rotation, scale (0.5×–2.0×), tilt", "Fixed", "Handles rotation and moderate perspective change"],
        ["Robustness", "Occlusion (50%+) and clutter", "Fixed", "High tolerance to missing edges; zero false accepts"],
        ["Accuracy", "Sub-pixel and sub-degree", "TBC", "Position, angle, and scale precision"]
    ]

    for r_idx, row in enumerate(rows6_data):
        bg = COLOR_WHITE if r_idx % 2 == 0 else COLOR_ROW_ALT
        for c_idx, val in enumerate(row):
            bold_val = True if c_idx == 0 else False
            color_val = COLOR_DARK
            set_cell_text(tbl6.cell(r_idx + 1, c_idx), val, font_size=Pt(10), bold=bold_val, color=color_val, bg_color=bg)

    # -----------------------------------------------------------------
    # SLIDE 7: What the 2D Engine Must Do
    # -----------------------------------------------------------------
    s7 = prs.slides[6]
    set_para_text(s7.shapes[0].text_frame.paragraphs[0], "WHAT THE 2D ENGINE MUST DO", font_size=Pt(24), color=COLOR_DARK)

    set_para_text(s7.shapes[3].text_frame.paragraphs[0], "VECTOR-BASED", font_size=Pt(12), bold=True, color=COLOR_DARK)
    set_para_text(s7.shapes[4].text_frame.paragraphs[0], 
                  "Match entirely on geometric contour vectors, eliminating raster pixel-by-pixel comparison.", 
                  font_size=Pt(11), color=COLOR_DARK)

    set_para_text(s7.shapes[7].text_frame.paragraphs[0], "MULTI-INSTANCE & SCALE", font_size=Pt(12), bold=True, color=COLOR_DARK)
    set_para_text(s7.shapes[8].text_frame.paragraphs[0], 
                  "Find every instance in one image across full rotation and seamless 0.5× to 2.0× scale.", 
                  font_size=Pt(11), color=COLOR_DARK)

    set_para_text(s7.shapes[11].text_frame.paragraphs[0], "POSE VARIATION", font_size=Pt(12), bold=True, color=COLOR_DARK)
    set_para_text(s7.shapes[12].text_frame.paragraphs[0], 
                  "Handle rotation, scale change, and moderate perspective tilt or distortion of the part.", 
                  font_size=Pt(11), color=COLOR_DARK)

    set_para_text(s7.shapes[15].text_frame.paragraphs[0], "ROBUSTNESS", font_size=Pt(12), bold=True, color=COLOR_DARK)
    set_para_text(s7.shapes[16].text_frame.paragraphs[0], 
                  "Stay reliable under 50%+ partial occlusion, shadows, and heavy background clutter.", 
                  font_size=Pt(11), color=COLOR_DARK)

    set_para_text(s7.shapes[17].text_frame.paragraphs[0], 
                  "All of this within a 50 ms budget per image, advancing from our in-house baseline.", 
                  font_size=Pt(12), bold=True, color=COLOR_TEAL)

    # -----------------------------------------------------------------
    # SLIDE 8: Section 03 Divider
    # -----------------------------------------------------------------
    s8 = prs.slides[7]
    set_para_text(s8.shapes[0].text_frame.paragraphs[0], "03", font_size=Pt(40), bold=True, color=COLOR_TEAL)
    set_para_text(s8.shapes[1].text_frame.paragraphs[0], "NEXT-GEN VECTOR MATCHING ENGINE", font_size=Pt(28), color=COLOR_DARK)

    # -----------------------------------------------------------------
    # SLIDE 9: Next-Gen Engine Requirements
    # -----------------------------------------------------------------
    s9 = prs.slides[8]
    set_para_text(s9.shapes[0].text_frame.paragraphs[0], "NEXT-GEN ENGINE REQUIREMENTS", font_size=Pt(24), color=COLOR_DARK)
    tbl9 = s9.shapes[1].table

    headers9 = ["Parameter", "Requirement", "Status", "Remarks"]
    for c, h in enumerate(headers9):
        set_cell_text(tbl9.cell(0, c), h, font_size=Pt(11), bold=True, color=COLOR_WHITE, bg_color=COLOR_TEAL)

    rows9_data = [
        ["Core foundation", "Pure vector engine in C++", "Fixed", "Advancing from existing in-house 2D core"],
        ["Scale invariance", "0.5× to 2.0× scale range", "Fixed", "Native scale handling without search slowdown"],
        ["Perspective tolerance", "Moderate out-of-plane tilt", "Fixed", "Compensates for camera and part skew"],
        ["Robustness", "Occlusion (50%+) and clutter", "Fixed", "High tolerance to missing edges and background noise"],
        ["Speed target", "Under 50 ms per image", "Fixed", "Target on 5–12 MP industrial frames"],
        ["Accuracy", "Sub-pixel position and angle", "TBC", "Validated on agreed TEAL benchmark datasets"]
    ]

    for r_idx, row in enumerate(rows9_data):
        bg = COLOR_WHITE if r_idx % 2 == 0 else COLOR_ROW_ALT
        for c_idx, val in enumerate(row):
            bold_val = True if c_idx == 0 else False
            color_val = COLOR_DARK
            set_cell_text(tbl9.cell(r_idx + 1, c_idx), val, font_size=Pt(10), bold=bold_val, color=color_val, bg_color=bg)

    # -----------------------------------------------------------------
    # SLIDE 10: Expected Next-Gen Pipeline
    # -----------------------------------------------------------------
    s10 = prs.slides[9]
    set_para_text(s10.shapes[0].text_frame.paragraphs[0], "EXPECTED NEXT-GEN PIPELINE", font_size=Pt(24), color=COLOR_DARK)

    set_para_text(s10.shapes[3].text_frame.paragraphs[0], "VECTOR MODEL", font_size=Pt(12), bold=True, color=COLOR_DARK)
    set_para_text(s10.shapes[4].text_frame.paragraphs[0], 
                  "Extract clean geometric vector contours from the part, free of pixel grids.", 
                  font_size=Pt(11), color=COLOR_DARK)

    set_para_text(s10.shapes[7].text_frame.paragraphs[0], "FAST HYPOTHESIS", font_size=Pt(12), bold=True, color=COLOR_DARK)
    set_para_text(s10.shapes[8].text_frame.paragraphs[0], 
                  "Rapidly generate candidate poses invariant to rotation, scale, and moderate tilt.", 
                  font_size=Pt(11), color=COLOR_DARK)

    set_para_text(s10.shapes[11].text_frame.paragraphs[0], "VECTOR REFINE", font_size=Pt(12), bold=True, color=COLOR_DARK)
    set_para_text(s10.shapes[12].text_frame.paragraphs[0], 
                  "Refine surviving candidates directly in vector space to achieve sub-pixel accuracy.", 
                  font_size=Pt(11), color=COLOR_DARK)

    set_para_text(s10.shapes[15].text_frame.paragraphs[0], "VERIFY & SCORE", font_size=Pt(12), bold=True, color=COLOR_DARK)
    set_para_text(s10.shapes[16].text_frame.paragraphs[0], 
                  "Score matches with occlusion and clutter in mind, reporting feature diagnostics.", 
                  font_size=Pt(11), color=COLOR_DARK)

    set_para_text(s10.shapes[17].text_frame.paragraphs[0], 
                  "Indicative flow only. The partner may propose a better approach.", 
                  font_size=Pt(12), bold=True, color=COLOR_TEAL)

    # -----------------------------------------------------------------
    # SLIDE 11: Section 04 Divider
    # -----------------------------------------------------------------
    s11 = prs.slides[10]
    set_para_text(s11.shapes[0].text_frame.paragraphs[0], "04", font_size=Pt(40), bold=True, color=COLOR_TEAL)
    set_para_text(s11.shapes[1].text_frame.paragraphs[0], "DELIVERY AND PARTNER SCOPE", font_size=Pt(28), color=COLOR_DARK)

    # -----------------------------------------------------------------
    # SLIDE 12: Deliverables, All in C++
    # -----------------------------------------------------------------
    s12 = prs.slides[11]
    set_para_text(s12.shapes[0].text_frame.paragraphs[0], "DELIVERABLES, ALL IN C++", font_size=Pt(24), color=COLOR_DARK)

    set_para_text(s12.shapes[3].text_frame.paragraphs[0], "C++ CORE", font_size=Pt(12), bold=True, color=COLOR_DARK)
    set_para_text(s12.shapes[4].text_frame.paragraphs[0], 
                  "The 2D pure vector matching engine, built as a high-performance C++ library.", 
                  font_size=Pt(11), color=COLOR_DARK)

    set_para_text(s12.shapes[7].text_frame.paragraphs[0], "PUBLIC API", font_size=Pt(12), bold=True, color=COLOR_DARK)
    set_para_text(s12.shapes[8].text_frame.paragraphs[0], 
                  "A clean, documented C and C++ API with zero dependency on the GUI.", 
                  font_size=Pt(11), color=COLOR_DARK)

    set_para_text(s12.shapes[11].text_frame.paragraphs[0], "GUI", font_size=Pt(12), bold=True, color=COLOR_DARK)
    set_para_text(s12.shapes[12].text_frame.paragraphs[0], 
                  "Integration with our C++ GUI to teach models, tune parameters and review results.", 
                  font_size=Pt(11), color=COLOR_DARK)

    set_para_text(s12.shapes[15].text_frame.paragraphs[0], "BINDINGS", font_size=Pt(12), bold=True, color=COLOR_DARK)
    set_para_text(s12.shapes[16].text_frame.paragraphs[0], 
                  "A Python binding or C API wrapper, whichever the partner finds most efficient.", 
                  font_size=Pt(11), color=COLOR_DARK)

    set_para_text(s12.shapes[17].text_frame.paragraphs[0], 
                  "Toolchain: Windows x64, MSVC, modern C++ (C++17 or later), to be confirmed.", 
                  font_size=Pt(12), bold=True, color=COLOR_TEAL)

    # -----------------------------------------------------------------
    # SLIDE 13: Partner Scope
    # -----------------------------------------------------------------
    s13 = prs.slides[12]
    p_bld = s13.shapes[3].text_frame.paragraphs
    set_para_text(p_bld[0], "Production-grade 2D pure vector engine in C++ (extend ours or build new)", font_size=Pt(14), color=COLOR_DARK)
    set_para_text(p_bld[1], "Native 0.5× to 2.0× scale invariance and moderate perspective compensation", font_size=Pt(14), color=COLOR_DARK)
    set_para_text(p_bld[2], "Robust matching under 50%+ occlusion and heavy background clutter", font_size=Pt(14), color=COLOR_DARK)
    set_para_text(p_bld[3], "Public C++ API with a Python or C wrapper and GUI integration", font_size=Pt(14), color=COLOR_DARK)

    p_prv = s13.shapes[6].text_frame.paragraphs
    set_para_text(p_prv[0], "Meet the speed target (under 50 ms) on real industrial images", font_size=Pt(14), color=COLOR_DARK)
    set_para_text(p_prv[1], "Validate accuracy and detection rate on an agreed TEAL dataset", font_size=Pt(14), color=COLOR_DARK)
    set_para_text(p_prv[2], "Benchmark and regression tests across scale and occlusion conditions", font_size=Pt(14), color=COLOR_DARK)
    set_para_text(p_prv[3], "Comprehensive documentation and sample integration code", font_size=Pt(14), color=COLOR_DARK)

    # -----------------------------------------------------------------
    # SLIDE 14: Machine Vision Use Cases
    # -----------------------------------------------------------------
    s14 = prs.slides[13]
    set_para_text(s14.shapes[0].text_frame.paragraphs[0], "MACHINE VISION USE CASES", font_size=Pt(24), color=COLOR_DARK)
    tbl14 = s14.shapes[1].table

    headers14 = ["Use case", "Industrial challenge", "Engine capability", "Remarks"]
    for c, h in enumerate(headers14):
        set_cell_text(tbl14.cell(0, c), h, font_size=Pt(11), bold=True, color=COLOR_WHITE, bg_color=COLOR_TEAL)

    rows14_data = [
        ["Part location and alignment", "Scale variation (0.5×–2.0×) and tilt", "Sub-pixel position, angle, and scale", "Guides downstream tools & gauging"],
        ["Robot guidance", "Parts at random angles and distances", "Fast multi-instance vector pose (<50 ms)", "Coordinates sent directly to robot"],
        ["Assembly verification", "50%+ occlusion by fasteners or clips", "Reliable detection with missing features", "Pass or fail presence check"],
        ["Inspection anchoring", "Vibration, thermal drift, and skew", "Sub-pixel reference tracking in vector space", "Follows part motion to anchor tools"],
        ["Counting and sorting", "Touching parts and cluttered conveyor", "Detects all instances without false hits", "Multi-instance sorting in high-speed lines"]
    ]

    for r_idx, row in enumerate(rows14_data):
        bg = COLOR_WHITE if r_idx % 2 == 0 else COLOR_ROW_ALT
        for c_idx, val in enumerate(row):
            bold_val = True if c_idx == 0 else False
            color_val = COLOR_DARK
            set_cell_text(tbl14.cell(r_idx + 1, c_idx), val, font_size=Pt(10), bold=bold_val, color=color_val, bg_color=bg)

    prs.save(dst_path)
    prs.save(dst_downloads)
    print("Updated successfully!")

if __name__ == "__main__":
    main()
