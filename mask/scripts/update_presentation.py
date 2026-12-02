 import pptx
from pptx.util import Pt
from pptx.dml.color import RGBColor

# Color definitions matching TEAL brand
COLOR_TEAL = RGBColor(0x00, 0xA0, 0x98)     # #00A098 Primary Teal
COLOR_DARK = RGBColor(0x4D, 0x4D, 0x4F)     # #4D4D4F Charcoal Text
COLOR_GRAY = RGBColor(0x8A, 0x8C, 0x8F)     # #8A8C8F Muted Gray Text
COLOR_WHITE = RGBColor(0xFF, 0xFF, 0xFF)    # White
COLOR_ROW_ALT = RGBColor(0xEE, 0xF8, 0xF7)  # Alternating table row background

FONT_FAMILY = "Century Gothic"

def update_para(p, text, font_name=FONT_FAMILY, font_size=Pt(14), bold=False, color=COLOR_DARK):
    p.text = text
    if len(p.runs) > 0:
        r = p.runs[0]
        r.font.name = font_name
        r.font.size = font_size
        r.font.bold = bold
        r.font.color.rgb = color

def update_cell(cell, text, font_name=FONT_FAMILY, font_size=Pt(11), bold=False, color=COLOR_DARK, bg_color=None):
    cell.text = text
    p = cell.text_frame.paragraphs[0]
    if len(p.runs) > 0:
        r = p.runs[0]
        r.font.name = font_name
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

    # -------------------------------------------------------------
    # SLIDE 1: Title Slide (Remove 3D completely)
    # -------------------------------------------------------------
    s1 = prs.slides[0]
    update_para(s1.shapes[0].text_frame.paragraphs[0], 
                "GEOMETRIC PATTERN MATCHING 2D", 
                font_name=FONT_FAMILY, font_size=Pt(26), bold=False, color=COLOR_DARK)
    update_para(s1.shapes[1].text_frame.paragraphs[0], 
                "Vendor discussion  |  Machine vision  |  October 2026", 
                font_name=FONT_FAMILY, font_size=Pt(12), bold=False, color=COLOR_GRAY)

    # -------------------------------------------------------------
    # SLIDE 2: Agenda (Remove 3D, replace with Next-Gen Vector Engine)
    # -------------------------------------------------------------
    s2 = prs.slides[1]
    update_para(s2.shapes[2].text_frame.paragraphs[0], "Overview", font_size=Pt(18), color=COLOR_DARK)
    update_para(s2.shapes[5].text_frame.paragraphs[0], "2D pattern matching baseline", font_size=Pt(18), color=COLOR_DARK)
    update_para(s2.shapes[8].text_frame.paragraphs[0], "Next-gen vector matching engine", font_size=Pt(18), color=COLOR_DARK)
    update_para(s2.shapes[11].text_frame.paragraphs[0], "Delivery and partner scope", font_size=Pt(18), color=COLOR_DARK)
    update_para(s2.shapes[14].text_frame.paragraphs[0], "Machine vision use cases", font_size=Pt(18), color=COLOR_DARK)

    # -------------------------------------------------------------
    # SLIDE 3: Overview (Replace 3D with next-gen pure vector vision)
    # -------------------------------------------------------------
    s3 = prs.slides[2]
    sh3 = s3.shapes[1]
    paras3 = sh3.text_frame.paragraphs
    update_para(paras3[0], 
                "We’re building a next-generation geometric pattern-matching engine for industrial machine vision. Our current 2D core runs in-house in C++ (<100 ms); the next step is advancing to pure vector matching.", 
                font_size=Pt(15), bold=True, color=COLOR_TEAL)
    update_para(paras3[1], 
                "• 2D Vector Core: Pure vector matching on geometric primitives rather than pixel/raster grid search", 
                font_size=Pt(13.5), bold=False, color=COLOR_DARK)
    update_para(paras3[2], 
                "• Wide Scale Invariance: Native 0.5× to 2.0× scale range via scale-invariant chord descriptors", 
                font_size=Pt(13.5), bold=False, color=COLOR_DARK)
    update_para(paras3[3], 
                "• Perspective & Tilt Tolerance: Affine 6-DoF compensation for moderate out-of-plane camera tilt", 
                font_size=Pt(13.5), bold=False, color=COLOR_DARK)
    update_para(paras3[4], 
                "• Occlusion & Clutter Robustness: Bounded M-estimators tolerate 50%+ occlusion and dense clutter", 
                font_size=Pt(13.5), bold=False, color=COLOR_DARK)
    update_para(paras3[5], 
                "• High-Speed Performance: Sub-50 ms target on 5–12 MP industrial frames in production-grade C++", 
                font_size=Pt(13.5), bold=False, color=COLOR_DARK)

    # -------------------------------------------------------------
    # SLIDE 4: Starting Point (Ground in existing engine vs next-gen goals)
    # -------------------------------------------------------------
    s4 = prs.slides[3]
    # Left column: Defined on our side (In-house features)
    sh_def = s4.shapes[3]
    paras_def = sh_def.text_frame.paragraphs
    update_para(paras_def[0], "• Production C++ core running in-house under 100 ms per image", font_size=Pt(13), color=COLOR_DARK)
    update_para(paras_def[1], "• Stratified edge sampling (50–2000 pt budget) with Otsu-Canny & Sobel fallback", font_size=Pt(13), color=COLOR_DARK)
    update_para(paras_def[2], "• AVX2 SIMD masked-gather dot product scoring + cached rotation tables", font_size=Pt(13), color=COLOR_DARK)
    update_para(paras_def[3], "• Sub-pixel & sub-degree parabolic interpolation (x, y, θ, scale)", font_size=Pt(13), color=COLOR_DARK)
    update_para(paras_def[4], "• Multi-instance matching with per-point G/Y/R quality diagnostics", font_size=Pt(13), color=COLOR_DARK)

    # Right column: To agree together (Next-gen scope)
    sh_agr = s4.shapes[6]
    paras_agr = sh_agr.text_frame.paragraphs
    update_para(paras_agr[0], "• Pure vector matching architecture (bypassing raster grid search)", font_size=Pt(13), color=COLOR_DARK)
    update_para(paras_agr[1], "• 0.5× to 2.0× scale invariance & affine/perspective tilt compensation", font_size=Pt(13), color=COLOR_DARK)
    update_para(paras_agr[2], "• Occlusion (50%+) and clutter tolerance metrics using robust M-estimators", font_size=Pt(13), color=COLOR_DARK)
    update_para(paras_agr[3], "• Sub-pixel accuracy targets (≤ 0.05 px, ≤ 0.02°) on agreed TEAL datasets", font_size=Pt(13), color=COLOR_DARK)
    update_para(paras_agr[4], "• Public C++ API integration with TEAL controller, Qt6 GUI & Python bindings", font_size=Pt(13), color=COLOR_DARK)

    # -------------------------------------------------------------
    # SLIDE 5: Section Divider 02
    # -------------------------------------------------------------
    s5 = prs.slides[4]
    update_para(s5.shapes[1].text_frame.paragraphs[0], "2D PATTERN MATCHING BASELINE", font_size=Pt(28), color=COLOR_DARK)

    # -------------------------------------------------------------
    # SLIDE 6: 2D Performance Targets (Table comparing baseline vs next-gen)
    # -------------------------------------------------------------
    s6 = prs.slides[5]
    update_para(s6.shapes[0].text_frame.paragraphs[0], "2D PERFORMANCE & ADVANCEMENT TARGETS", font_size=Pt(24), color=COLOR_DARK)
    tbl6 = s6.shapes[1].table

    headers6 = ["Parameter", "In-House Baseline", "Next-Gen Target", "Remarks"]
    for c, h in enumerate(headers6):
        update_cell(tbl6.cell(0, c), h, font_size=Pt(11), bold=True, color=COLOR_WHITE, bg_color=COLOR_TEAL)

    rows6_data = [
        ["Speed", "Under 100 ms per image", "Under 50 ms per image", "High-res industrial frames (5–12 MP)"],
        ["Matching basis", "Edge-gradient raster search", "Pure vector-based matching", "No pixel-wise or dense raster grid search"],
        ["Scale range", "Narrow (0.90× – 1.10×)", "Wide (0.5× – 2.0×)", "Scale-invariant vector chord ratios / Hough"],
        ["Pose variation", "Rotation (±180°), 2D rigid", "Affine 6-DoF (tilt & shear)", "Compensates moderate out-of-plane camera tilt"],
        ["Robustness", "G/Y/R quality scoring", "Robust M-estimator (≥50% occl.)", "Heavy background clutter rejected, zero false accepts"],
        ["Accuracy", "Sub-pixel (parabolic fit)", "Sub-pixel (≤ 0.05 px, ≤ 0.02°)", "Precision gauging, alignment, and robot guidance"]
    ]

    for r_idx, row in enumerate(rows6_data):
        bg = COLOR_WHITE if r_idx % 2 == 0 else COLOR_ROW_ALT
        for c_idx, val in enumerate(row):
            bold_val = True if c_idx == 0 else False
            color_val = COLOR_TEAL if c_idx == 2 else COLOR_DARK
            update_cell(tbl6.cell(r_idx + 1, c_idx), val, font_size=Pt(10), bold=bold_val, color=color_val, bg_color=bg)

    # -------------------------------------------------------------
    # SLIDE 7: What the Engine Must Do (Next-Gen Pillars)
    # -------------------------------------------------------------
    s7 = prs.slides[6]
    update_para(s7.shapes[0].text_frame.paragraphs[0], "WHAT THE NEXT-GEN ENGINE MUST DO", font_size=Pt(24), color=COLOR_DARK)
    update_para(s7.shapes[3].text_frame.paragraphs[0], "PURE VECTOR-BASED", font_size=Pt(12), bold=True, color=COLOR_DARK)
    update_para(s7.shapes[4].text_frame.paragraphs[0], 
                "Match on vectorized geometric primitives (chords, segments, edgels), eliminating raster pixel grid search.", 
                font_size=Pt(11), color=COLOR_DARK)

    update_para(s7.shapes[7].text_frame.paragraphs[0], "WIDE SCALE (0.5× – 2.0×)", font_size=Pt(12), bold=True, color=COLOR_DARK)
    update_para(s7.shapes[8].text_frame.paragraphs[0], 
                "Inherently scale-invariant vector relationships; search wide scale without combinatorial pyramid re-scans.", 
                font_size=Pt(11), color=COLOR_DARK)

    update_para(s7.shapes[11].text_frame.paragraphs[0], "PERSPECTIVE & TILT", font_size=Pt(12), bold=True, color=COLOR_DARK)
    update_para(s7.shapes[12].text_frame.paragraphs[0], 
                "Handle moderate out-of-plane tilt, shearing, and perspective foreshortening via 6-DoF affine alignment.", 
                font_size=Pt(11), color=COLOR_DARK)

    update_para(s7.shapes[15].text_frame.paragraphs[0], "ROBUSTNESS", font_size=Pt(12), bold=True, color=COLOR_DARK)
    update_para(s7.shapes[16].text_frame.paragraphs[0], 
                "Stay reliable under 50–70% partial occlusion, shadows, and dense background clutter with zero false accepts.", 
                font_size=Pt(11), color=COLOR_DARK)

    update_para(s7.shapes[17].text_frame.paragraphs[0], 
                "Advancing from our <100 ms in-house engine into a sub-50 ms production-grade pure vector matcher.", 
                font_size=Pt(12), bold=True, color=COLOR_TEAL)

    # -------------------------------------------------------------
    # SLIDE 8: Section Divider 03 (Replaces 3D Pattern Matching)
    # -------------------------------------------------------------
    s8 = prs.slides[7]
    update_para(s8.shapes[0].text_frame.paragraphs[0], "03", font_size=Pt(40), bold=True, color=COLOR_TEAL)
    update_para(s8.shapes[1].text_frame.paragraphs[0], "NEXT-GEN VECTOR MATCHING ENGINE", font_size=Pt(28), color=COLOR_DARK)

    # -------------------------------------------------------------
    # SLIDE 9: Next-Gen Requirements Table (Replaces 3D Requirements)
    # -------------------------------------------------------------
    s9 = prs.slides[8]
    update_para(s9.shapes[0].text_frame.paragraphs[0], "NEXT-GEN ENGINE REQUIREMENTS", font_size=Pt(24), color=COLOR_DARK)
    tbl9 = s9.shapes[1].table

    headers9 = ["Parameter", "Requirement", "Status", "Remarks"]
    for c, h in enumerate(headers9):
        update_cell(tbl9.cell(0, c), h, font_size=Pt(11), bold=True, color=COLOR_WHITE, bg_color=COLOR_TEAL)

    rows9_data = [
        ["Core Foundation", "Pure vector matching in C++", "Fixed", "Advancing from existing in-house engine"],
        ["Scale Invariance", "0.5× to 2.0× continuous scale", "Fixed", "Scale-invariant chord ratios & Hough voting"],
        ["Perspective & Tilt", "Affine 6-DoF (mild out-of-plane tilt)", "Fixed", "Handles perspective foreshortening & shear"],
        ["Occlusion Tolerance", "Up to 50–70% part occlusion", "Fixed", "Robust M-estimators (Tukey/Huber loss)"],
        ["Clutter Rejection", "Dense textured background rejection", "Fixed", "Relational consistency graph pruning"],
        ["Speed & Accuracy", "Under 50 ms / frame (≤ 0.05 px)", "Fixed", "SIMD AVX2 vectorized C++ core library"]
    ]

    for r_idx, row in enumerate(rows9_data):
        bg = COLOR_WHITE if r_idx % 2 == 0 else COLOR_ROW_ALT
        for c_idx, val in enumerate(row):
            bold_val = True if c_idx == 0 else False
            color_val = COLOR_TEAL if c_idx == 2 else COLOR_DARK
            update_cell(tbl9.cell(r_idx + 1, c_idx), val, font_size=Pt(10), bold=bold_val, color=color_val, bg_color=bg)

    # -------------------------------------------------------------
    # SLIDE 10: Next-Gen Vector Pipeline (Replaces Expected 3D Pipeline)
    # -------------------------------------------------------------
    s10 = prs.slides[9]
    update_para(s10.shapes[0].text_frame.paragraphs[0], "NEXT-GEN PURE VECTOR PIPELINE", font_size=Pt(24), color=COLOR_DARK)
    update_para(s10.shapes[3].text_frame.paragraphs[0], "VECTORIZE", font_size=Pt(12), bold=True, color=COLOR_DARK)
    update_para(s10.shapes[4].text_frame.paragraphs[0], 
                "Extract sub-pixel edgel chains & geometric primitives from template and scene; zero raster dependencies.", 
                font_size=Pt(11), color=COLOR_DARK)

    update_para(s10.shapes[7].text_frame.paragraphs[0], "INVARIANT HASHING", font_size=Pt(12), bold=True, color=COLOR_DARK)
    update_para(s10.shapes[8].text_frame.paragraphs[0], 
                "Generate scale-invariant chord descriptors; vote into decoupled accumulator for rapid candidate generation.", 
                font_size=Pt(11), color=COLOR_DARK)

    update_para(s10.shapes[11].text_frame.paragraphs[0], "AFFINE ALIGNMENT", font_size=Pt(12), bold=True, color=COLOR_DARK)
    update_para(s10.shapes[12].text_frame.paragraphs[0], 
                "Refine pose via iterative closest vector / Lie-algebra alignment, compensating for perspective tilt & scale.", 
                font_size=Pt(11), color=COLOR_DARK)

    update_para(s10.shapes[15].text_frame.paragraphs[0], "ROBUST VERIFY", font_size=Pt(12), bold=True, color=COLOR_DARK)
    update_para(s10.shapes[16].text_frame.paragraphs[0], 
                "Verify using bounded M-estimator loss, reporting G/Y/R point quality and rejecting clutter false-positives.", 
                font_size=Pt(11), color=COLOR_DARK)

    update_para(s10.shapes[17].text_frame.paragraphs[0], 
                "Proposed vector architecture. Collaborator may propose optimized algorithmic variations.", 
                font_size=Pt(12), bold=True, color=COLOR_TEAL)

    # -------------------------------------------------------------
    # SLIDE 11: Section Divider 04
    # -------------------------------------------------------------
    s11 = prs.slides[10]
    update_para(s11.shapes[0].text_frame.paragraphs[0], "04", font_size=Pt(40), bold=True, color=COLOR_TEAL)
    update_para(s11.shapes[1].text_frame.paragraphs[0], "DELIVERY AND PARTNER SCOPE", font_size=Pt(28), color=COLOR_DARK)

    # -------------------------------------------------------------
    # SLIDE 12: Deliverables, All in C++ (Remove 3D)
    # -------------------------------------------------------------
    s12 = prs.slides[11]
    update_para(s12.shapes[0].text_frame.paragraphs[0], "DELIVERABLES, ALL IN C++", font_size=Pt(24), color=COLOR_DARK)
    update_para(s12.shapes[3].text_frame.paragraphs[0], "C++ CORE ENGINE", font_size=Pt(12), bold=True, color=COLOR_DARK)
    update_para(s12.shapes[4].text_frame.paragraphs[0], 
                "The 2D pure vector matching engine, built as a standalone high-performance C++ library.", 
                font_size=Pt(11), color=COLOR_DARK)

    update_para(s12.shapes[7].text_frame.paragraphs[0], "PUBLIC API", font_size=Pt(12), bold=True, color=COLOR_DARK)
    update_para(s12.shapes[8].text_frame.paragraphs[0], 
                "A clean, documented C and C++ API schema (learnModel, processImage, processBatch) decoupled from UI.", 
                font_size=Pt(11), color=COLOR_DARK)

    update_para(s12.shapes[11].text_frame.paragraphs[0], "GUI INTEGRATION", font_size=Pt(12), bold=True, color=COLOR_DARK)
    update_para(s12.shapes[12].text_frame.paragraphs[0], 
                "Integration with TEAL's Qt6 GUI to teach models, tune parameters and review G/Y/R diagnostic results.", 
                font_size=Pt(11), color=COLOR_DARK)

    update_para(s12.shapes[15].text_frame.paragraphs[0], "BINDINGS", font_size=Pt(12), bold=True, color=COLOR_DARK)
    update_para(s12.shapes[16].text_frame.paragraphs[0], 
                "High-performance Python wrapper (pybind11) and C API for seamless deployment in production vision lines.", 
                font_size=Pt(11), color=COLOR_DARK)

    update_para(s12.shapes[17].text_frame.paragraphs[0], 
                "Toolchain: Windows x64, MSVC, modern C++ (C++17 or later), AVX2 instruction set.", 
                font_size=Pt(12), bold=True, color=COLOR_TEAL)

    # -------------------------------------------------------------
    # SLIDE 13: Partner Scope (Remove 3D, add vector scope)
    # -------------------------------------------------------------
    s13 = prs.slides[12]
    sh_bld = s13.shapes[3]
    paras_bld = sh_bld.text_frame.paragraphs
    update_para(paras_bld[0], "• Production-grade 2D pure vector engine in C++ (advancing from our codebase)", font_size=Pt(13), color=COLOR_DARK)
    update_para(paras_bld[1], "• Scale-invariant matching across 0.5× to 2.0× range without pyramid rescans", font_size=Pt(13), color=COLOR_DARK)
    update_para(paras_bld[2], "• Affine/perspective compensation for moderate out-of-plane camera tilt", font_size=Pt(13), color=COLOR_DARK)
    update_para(paras_bld[3], "• Robust M-estimator scoring tolerating 50%+ occlusion and background clutter", font_size=Pt(13), color=COLOR_DARK)

    sh_prv = s13.shapes[6]
    paras_prv = sh_prv.text_frame.paragraphs
    update_para(paras_prv[0], "• Meet the < 50 ms speed target on 5–12 MP industrial benchmark images", font_size=Pt(13), color=COLOR_DARK)
    update_para(paras_prv[1], "• Validate accuracy and 100% detection rate on agreed TEAL manufacturing dataset", font_size=Pt(13), color=COLOR_DARK)
    update_para(paras_prv[2], "• Occlusion (50%+) and clutter stress benchmarks with zero false accepts", font_size=Pt(13), color=COLOR_DARK)
    update_para(paras_prv[3], "• Automated regression suite, full API documentation, and sample code", font_size=Pt(13), color=COLOR_DARK)

    # -------------------------------------------------------------
    # SLIDE 14: Machine Vision Use Cases (Remove 3D, Rich 2D Industrial)
    # -------------------------------------------------------------
    s14 = prs.slides[13]
    update_para(s14.shapes[0].text_frame.paragraphs[0], "MACHINE VISION USE CASES", font_size=Pt(24), color=COLOR_DARK)
    tbl14 = s14.shapes[1].table

    headers14 = ["Application", "Industrial Challenge", "Vector Engine Function", "Operational Value"]
    for c, h in enumerate(headers14):
        update_cell(tbl14.cell(0, c), h, font_size=Pt(11), bold=True, color=COLOR_WHITE, bg_color=COLOR_TEAL)

    rows14_data = [
        ["Precision Part Alignment", "Scale variation (0.5×–2.0×) & camera tilt", "6-DoF affine vector pose (x, y, θ, s)", "Sub-pixel guidance (≤0.05 px) for pick-and-place"],
        ["Robot Guidance", "Random orientation & conveyor distance shifts", "Multi-instance vector matching across ±180°", "Reliable robot grip coordinates in <50 ms"],
        ["Assembly Verification", "50%+ occlusion from fasteners, clips, or hands", "Robust M-estimator & variable-weight scoring", "Verifies presence and fit without false rejects"],
        ["Stamped Metal Inspection", "Specular reflection, oil sheen & low contrast", "Edge-gradient orientation invariant to lighting", "Anchor for precision dimension gauging"],
        ["High-Speed Sorting & Counting", "Dense clutter & touching parts on conveyor", "Relational graph pruning & sub-pixel NMS", "Zero false accepts; full count verification (<50 ms)"]
    ]

    for r_idx, row in enumerate(rows14_data):
        bg = COLOR_WHITE if r_idx % 2 == 0 else COLOR_ROW_ALT
        for c_idx, val in enumerate(row):
            bold_val = True if c_idx == 0 else False
            color_val = COLOR_TEAL if c_idx == 2 else COLOR_DARK
            update_cell(tbl14.cell(r_idx + 1, c_idx), val, font_size=Pt(10), bold=bold_val, color=color_val, bg_color=bg)

    # -------------------------------------------------------------
    # SLIDE 15: Thank You (Kept intact with TEAL branding)
    # -------------------------------------------------------------
    # Remains intact as per template

    # Save to workspace and Downloads
    prs.save(dst_path)
    prs.save(dst_downloads)
    print("Presentation saved successfully to:")
    print("  ", dst_path)
    print("  ", dst_downloads)

if __name__ == "__main__":
    main()

