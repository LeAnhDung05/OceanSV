# Ocean Survival · Nâng cấp Đồ họa Photorealistic, Bản đồ Lá 2K, Siêu Đảo 8.787 Cây, Hiệu năng, HUB/HUD & Dao Phay Việt Nam (UE 5.9 · v16 → v19)

**UE 5.9 C++ · Metal SM6 / PC DX12 · Lumen GI · Virtual Shadow Maps (VSM) · Nanite Foliage (`PreserveArea`) · Runtime Virtual Texture (RVT) · 3D Volumetric Clouds · Burley Subsurface Skin · Dual-Scale 2K Micro-Detail Shaders · Bộ Bản Đồ Lá Thực Vật 2K (`TropicalLeaf19` & `CanopySpray19` 24 lá) · Siêu Đảo Bình Minh `192.779 m²` · `8.787` Cây Rừng Phủ Kín 100% Đỉnh Đồi · Thảm Cỏ `35 × 35 m` · `F7` Preset Đồ họa · HUD Thở & HUB Kính Mờ · Dao Phay Rèn Thủ Công Việt Nam**

Bản nâng cấp **v19** tiếp nối trực tiếp v16–v18 nhằm đẩy **mật độ rừng rậm toàn quần đảo** và **độ chi tiết lá cây** lên chuẩn cận cảnh photorealistic trên UE 5.9:
- **Tăng mật độ rừng lên `8.787` cây thân gỗ** (+52,6% so với `5.760` ở v18, gấp **4,34×** bản gốc `2.023`), xóa sạch **100% các đỉnh đồi trọc** trên toàn bộ Siêu Đảo Bình Minh `192.779 m²` (gồm cả đỉnh `(-568, -150)` cao `54–57 m`) cùng Đảo San Hô và Đảo Mỏm Đá, trong khi giảm số tam giác tại điểm khởi đầu xuống `2.568.282` (< ngưỡng 3M) và cắm gốc chống hở rễ trên vách dốc.
- **Nâng cấp đột phá độ chi tiết lá cây với 2 bộ bản đồ PBR thực vật 2K (`2048 × 2048`)** mới biên soạn (`T_TropicalLeaf19_*_2k` & `T_CanopySpray19_*_2k`), **bóng đổ VSM cắt hình 24 lá thực sự** (`LeafShadow16.hlsl`), **tán xạ ngược sáng SSS theo mật độ mạch gân lá**, **normal vi gân xoay 2,4× cho dương xỉ & cỏ**, và **nâng cấp hình học lá cong 3D** cho `Bàng Biển`, `Dứa Dại` (44 lá/tán), `Tra Biển` (gập chữ V 3D) và `Cây Đa` (13 chùm lá cong).
- Bảo toàn tuyệt đối 100% logic sinh tồn, SaveGame (`OSV1`/`OSV2` → `OSV3`), địa hình & PCG 5 tầng Task 1–5 (`x > -226 m`) và giữ khung hình mượt **`30,6–34,6 FPS`** ở `F7 Hiệu năng` (1080p/720p).

---

## 1. Ảnh đối chiếu thực tế UE 5.9 · v19 (1920 × 1080 · Metal SM6 · Không hậu kỳ)

### 1.1 Đột phá Độ chi tiết Lá Cây 2K & Mật độ Rừng 8.787 Cây (v19)

| Hạng mục nâng cấp | Ảnh thực tế UE 5.9 (v19 · 1080p) | Chi tiết kỹ thuật nổi bật |
|---|---|---|
| **Cận cảnh macro lá rộng 2K** (`Taro`, dương xỉ & cỏ nền) | [V19_TaroMacro_2K.png](Images/V19_TaroMacro_2K.png) | Bản đồ PBR lá thực vật `T_TropicalLeaf19_*_2k` (`2048×2048`): rãnh gân chính vát nhọn, **18 cặp gân phụ cong bất đối xứng**, các múi thịt lá phồng nổi bắt nắng, mạng tế bào li ti, đốm lá tự nhiên, lớp cutin sáp bóng mặt trên (`TwoSidedSign`) và dương xỉ cắt alpha 2K bên dưới. |
| **Lá 3D gập chữ V & ngược sáng SSS** (`Tra Biển`, `Dứa Dại`, `Bàng Biển`, `Cây Đa`) | [V19_JungleBanyan_Dense.png](Images/V19_JungleBanyan_Dense.png) | Hình học lá 3D gập sống gân trên `SM_BeachHibiscus` (`detail=True`, `5` bước cong) kết hợp normal 2K và độ dày mạch gân (`LeafMask.g`) làm thịt lá phát sáng lục-vàng `#B8D95B` khi ngược sáng trong khi gân lá hiện rõ đường nét; bên trái là `SM_WildPandanus` 44 lá và `SM_SeaAlmond` tầng lá xanh-đỏ đồng. |
| **Tán rừng 24 lá trên đầu & bóng đổ lá VSM** (Khe suối Thác Mây) | [V19_CanopyOverhead_Leaves.png](Images/V19_CanopyOverhead_Leaves.png) | Bộ atlas `T_CanopySpray19_*_2k` (**24 lá xếp chồng 3 tầng sâu** có răng cưa và góc nghiêng normal 3D riêng cho từng lá) kết hợp `LeafShadow16.hlsl` đổ bóng lá thực vật sắc nét lên khối đá rêu bên dưới, cùng tán dừa ngược sáng và hoa chuối rừng. |
| **Khe suối Thác Mây & thảm dương xỉ/lá rộng** | [V19_LeafMacro_Broad.png](Images/V19_LeafMacro_Broad.png) | Dương xỉ & cỏ cắt alpha (`Attrib.x == 10..11`) được hòa thêm bản đồ normal vi gân xoay `2,4×` (`LeafDetailBump`), đổ bóng đan xen rõ nét lên bờ đá nắng cạnh thác nước. |
| **Cụm cây đảo hoang ven biển 3D** (`Bàng Biển`, `Dứa Dại`, `Tra Biển`) | [V19_CoastalFlora_3DLeaves.png](Images/V19_CoastalFlora_3DLeaves.png) | `SM_SeaAlmond` nâng cấp `7` lá/chùm × `6` bước cong (`19.300` tam giác) với sắc lá xanh ngọc pha lá già đỏ đồng, `SM_BeachHibiscus` hoa vàng lá 3D nổi khối và cỏ cồn cát phủ dày trên bãi cát Nam. |
| **Đường mòn rừng tre & bóng tán lá VSM** | [V19_BambooTrail_Dense.png](Images/V19_BambooTrail_Dense.png) | Ánh nắng xuyên qua rừng tre và tán 24 lá in đốm sáng tự nhiên trên nền đất mùn, bên phải là `SM_WildPandanus` 44 lá quả cam rực rỡ giữa thảm cỏ `35 × 35 m`. |
| **Biển tán rừng rậm 24 lá phía Nam** (Góc cao cận tán) | [V19_MegaJungle_Canopy.png](Images/V19_MegaJungle_Canopy.png) | Nhìn trực diện các cụm **24 lá riêng biệt** (`CanopySpray19`) của `SM_JungleBanyan` (13 chùm lá cong 3D + rễ khí sinh) và rừng `Canopy`/`SeaAlmond` dày đặc leo kín các sườn núi về tận đỉnh xa. |
| **Toàn cảnh trên không Siêu Đảo `8.787` cây (So sánh 1:1 với v18)** | **Sau (v19):** [V19_MegaIsland_Aerial.png](Images/V19_MegaIsland_Aerial.png) · **Trước (v18):** [V18_MegaIsland_Aerial.png](Images/V18_MegaIsland_Aerial.png) | Cùng tọa độ góc máy `(-810, 135)`: **xóa sạch 100% các đỉnh đồi trọc cũ** (đỉnh Tây Nam `(-568, -150)`, bán đảo cực Nam và vịnh Đông Nam), phủ kín **`8.787` cây thân gỗ** liền mạch từ mép bãi cát tới đỉnh núi trên cả 3 đảo. |

---

### 1.2 Ảnh đối chiếu các hạng mục v16 → v18 (Mặt đất, Thân cây, Tay & Dụng cụ, HUB/HUD, PCG 5 tầng)

| Hạng mục | Trước (v1.5 / Task 5 SM5) | Sau (UE 5.9 SM6 v16–v18) |
|---|---|---|
| Mặt đất rừng & Bãi cát cận cảnh 2K (v18) | — | [V18_Ground_MicroDetail.png](Images/V18_Ground_MicroDetail.png) · [V18_BeachSand_Detail.png](Images/V18_BeachSand_Detail.png) |
| Thân cây rêu, đốt tre & lá ven suối (v18) | — | [V18_Bark_Leaves_Detail.png](Images/V18_Bark_Leaves_Detail.png) |
| Tay nhân vật (vân da, móng keratin, dây da cổ tay) + Dao Phay / Rìu đá / Giáo gỗ (v18) | — | [V18_Hand_DaoPhay_Close.png](Images/V18_Hand_DaoPhay_Close.png) · [V18_Hand_Axe_Close.png](Images/V18_Hand_Axe_Close.png) · [V18_Hand_Spear_Close.png](Images/V18_Hand_Spear_Close.png) |
| Vịnh cực Nam & Hải đồ Siêu Đảo trong HUB (v18) | — | [V18_SouthBay_Jungle.png](Images/V18_SouthBay_Jungle.png) · [V18_HUB_MegaMap.png](Images/V18_HUB_MegaMap.png) |
| Túi đồ & Công thức rèn Dao Phay Việt Nam (v17) | — | [V17_Bag_DaoPhay.png](Images/V17_Bag_DaoPhay.png) |
| HUD Tối giản ("HUD Thở") — Khỏe vs Cảnh báo <30% | [01-RungDuoiTanLa.png](../Preview/v15/01-RungDuoiTanLa.png) | [V17_HUD_Minimal.png](Images/V17_HUD_Minimal.png) · [V17_HUD_LowVitals.png](Images/V17_HUD_LowVitals.png) |
| Bãi cát sóng vỗ, Bình minh & Thác Mây | [15-BaiCat.png](../Preview/v15/15-BaiCat.png) · [08-BinhMinh.png](../Preview/v15/08-BinhMinh.png) · [06-ThacMay.png](../Preview/v15/06-ThacMay.png) | [V17_BeachSurf.png](Images/V17_BeachSurf.png) · [V16_DawnOcean.png](Images/V16_DawnOcean.png) · [V16_ThacMay.png](Images/V16_ThacMay.png) |
| PCG 5 tầng Đảo Bình Minh (Đường mòn / Gốc tre / Đá rêu / Ven suối) | [BambooTrail.png](../Task5/BambooTrail.png) | [PCG_V16_BambooTrail.png](Images/PCG_V16_BambooTrail.png) · [PCG_V16_BambooRoots.png](Images/PCG_V16_BambooRoots.png) · [PCG_V16_ForestStone.png](Images/PCG_V16_ForestStone.png) · [PCG_V16_Riverside.png](Images/PCG_V16_Riverside.png) |

---

## 2. Chi tiết kỹ thuật các nâng cấp UE 5.9 (v16 → v19)

### 2.1 Nâng cấp Bộ Bản Đồ Lá Thực Vật 2K, Hình Học Lá 3D & Bóng Đổ Lá VSM (v19)
- **Hai bộ bản đồ PBR lá thực vật 2K (`Tools/Visuals/leaf_maps.py` → `Content/Art/Surfaces/` → `/Game/OceanMaterials/`)**:
  - `T_TropicalLeaf19_diff_2k` / `nor_2k` / `mask_2k` (`2048×2048`, dùng cho mọi lá rộng `Attrib.x < 9,5` — Chuối, Môn, Gừng, Chuối mỏ két, Dừa, Bàng Biển, Dứa Dại, Tra Biển, Tre, Nguyệt Quế): gân chính lõm giữa vát nhọn từ cuống tới chóp, 18 cặp gân phụ cong bất đối xứng, múi thịt lá phồng 3D bắt nắng, mạng gân tế bào đa cấp, độ dày truyền sáng SSS (`G`), độ nhám cutin (`B`) và AO rãnh gân (`A`).
  - `T_CanopySpray19_diff_2k` / `nor_2k` / `mask_2k` (`2048×2048`, `TMGS_Sharpen4`, dùng cho mọi chùm tán trên cao `Attrib.x > 11,5` — `Canopy`, `JungleBanyan`, `Fig`, `Cinnamon`, `HillCrown`, `HillFar`): cành 24 lá răng cưa xếp chồng 3 tầng sâu trong miền UV hình thoi, không cắt phẳng mép, mỗi lá mang góc nghiêng pháp tuyến 3D riêng biệt + bóng đổ chồng giữa các lá (`AO`) + viền nền xanh chống đen mipmap.
- **Shader lá & bóng đổ lá mới (`Leaves16.hlsl`, `LeafShadow16.hlsl`, `OceanPhotorealisticAssets.cpp`)**:
  - Nối toàn bộ 6 texture 2K qua shared sampler (`SSM_Clamp_WorldGroupSettings` / `SSM_Wrap_WorldGroupSettings`) để tối ưu số lượng sampler trên cả Metal SM6 lẫn DX12; trích xuất đủ 4 kênh tuyến tính qua chân `RGBA` (`BC3/DXT5`).
  - Bổ sung `LeafShadow16.hlsl` cho `M_Leaves16` & `M_Leaves16_Static` (giữ nguyên `LeafShadow.hlsl` cũ của v1.5) giúp Virtual Shadow Maps đổ bóng hình **24 lá thật** của tán rừng thay vì mảng thoi thô; kèm công thức giữ độ dày alpha ở tầm xa (`distBoost`) chống mỏng tán trên đồi xa.
  - Hòa thêm `LeafDetailBump` (`T_TropicalLeaf19_nor_2k` xoay góc tỷ lệ `2,4×`) vào nhóm dương xỉ & cỏ cắt alpha (`Attrib.x == 10..11`) khi lại gần.
- **Nâng cấp hình học lá cong 3D (`Tools/Visuals/tropical_extra.py` → `Content/Art/Island.osm` → Nanite `PreserveArea`)**:
  - `SM_SeaAlmond`: tăng từ `6` lên `7` lá/chùm và `4` lên `6` bước cong 3D (`19.300` tam giác).
  - `SM_WildPandanus`: tăng từ `36` lên `44` lá dứa xoắn/tán (`4.800` tam giác).
  - `SM_BeachHibiscus`: bật `detail=True` (gập sống gân chữ V + vồng 3D) và tăng lên `5` bước cong (`4.662` tam giác).
  - `SM_JungleBanyan`: tăng từ `10` lên `13` chùm tán/cành với `detail=True` (`6.428` tam giác).

### 2.2 Đẩy Mật Độ Rừng Lên 8.787 Cây & Xóa Sạch Đỉnh Đồi Trọc (v19)
- **Phủ kín toàn bộ Siêu Đảo Bình Minh `192.779 m²` & hai đảo vệ tinh (`Source/OceanSurvival/Core/Flora.h`)**:
  - Tối ưu nhánh đường chân trời (`>231 m`) chuyển các tán cây lớn (`Bamboo`, `Cinnamon`, `Canopy`, `Fig`, `SeaAlmond`, `JungleBanyan`) sang `HillFar` (62 tam giác) giúp tăng mạnh số lượng cây toàn đảo mà vẫn **giảm** tam giác tại điểm khởi đầu từ `2.611.866` (v18) xuống **`2.568.282` (v19)**.
  - Bổ sung lượt phủ đỉnh đồi cao `1c` (`1.500` lượt, `h = 26–82 m`), lượt rừng siêu dày phía Nam `1d` (`9.400` lượt, `x ≤ -340 m`), lượt làm dày dải Bắc/Trung `1e` (`1.150` lượt ngoài ô PCG Task 1–5 và bãi khởi đầu), và tăng mật độ Đảo San Hô & Đảo Mỏm Đá (`1.850` lượt/đảo).
  - Ràng buộc độ dốc chặt cho cây rễ bạnh lớn (`JungleBanyan` chỉ đặt ở `slope < 0,32`, `SeaAlmond`/`Fig` ở `slope < 0,42`) kết hợp cắm sâu gốc theo độ dốc (`≤ 0,28 m`), đảm bảo không hở rễ trên vách đá dốc.
  - Tổng thể đạt **`8.787` cây thân gỗ** (`1.253` khóm tre, `1.731` cây quế rừng, `2.618` bụi vách núi, `2.068` bụi nguyệt quế, `1.056` cây mây) và **`0` ô đỉnh đồi trọc**.

### 2.3 Nền tảng Photorealistic Micro-Detail, Mở Rộng Đảo, HUB & Dao Phay (v16 → v18)
- **Mặt đất & Thân cây (`M_Coast16`, `M_Landscape_RVT`, `M_Tropics16`)**: normal 2K đa tỷ lệ (`1×` + `3,4×`/`3,2×` xoay góc), kênh `AmbientOcclusion`, gợn cát gió + hạt thạch anh tròn 2–3 mm, rãnh vỏ cây sâu, rêu leo theo chiều cao RVT và đốt tre gờ nổi + vòng phấn trắng.
- **Tay nhân vật & Dụng cụ (`M_HandSkin16`, `M_Tropics16`)**: biểu bì vân da hình thoi + nếp khớp + móng tay keratin bóng (`Roughness 0,17`), tách riêng dây da cổ tay (`SubsurfaceOpacity = 0`) & vòng đồng/ngọc; **Dao Phay Việt Nam (`Cleaver`)** rèn thủ công (`2 Gỗ + 4 Đá + 2 Lá cọ` + `Lửa trại`, phím `4`, chặt cây dừa 2 nhát), lưỡi rìu/giáo đá ghè vỏ sò và dây thừng xoắn 3 tao.
- **Thảm cỏ `35 × 35 m` (`ForestFloor.h`, `OceanWorld.cpp`)**: `49` ô (`7 × 7`), `3.162.184` tam giác chi tiết phủ cả cồn cát ven biển lẫn rừng sâu.

---

## 3. Kiểm chứng hồi quy v19 (100% Đạt · 0 Lỗi · 0 Cảnh báo)

| Bộ kiểm thử | Lệnh chạy | Kết quả |
|---|---|---|
| Build Editor | `Build.sh OceanSurvivalEditor Mac Development` | **Succeeded** (`0` lỗi, `0` cảnh báo) |
| Import 6 bản đồ lá 2K & Bake Nanite | `-run=OceanPrepare -NullRHI` | **Đạt** (`0` lỗi, `0` cảnh báo; 6 texture `2048×2048`, `M_Leaves16`/`M_Leaves16_Static`, Nanite `PreserveArea` trên 66 mesh tán lá) |
| Mô phỏng lõi C++ | `./Scripts/test-core.sh` | **37 / 37 PASS** (`192.779 m²` liền mạch 100%, **`8.787` cây rừng**, `2.568.282` tam giác spawn, `49` ô cỏ `3.162.184` tam giác, `113` mesh, Dao Phay & `OSV1`/`OSV2`/`OSV3`) |
| Kiểm tra địa hình (Task 1) | `-run=OceanTerrainExport -Verify -NullRHI` | **Đạt** (`0` lỗi, `0` cảnh báo) |
| Kiểm tra PCG 5 tầng (Task 2–5) | `-run=OceanPCGSurvey -Verify -Forest -NullRHI` | **Đạt** (`0` lỗi, `0` cảnh báo; 100% khớp 2 lượt xóa cache: `178/178` T1–2, `672/672` T3, `2.280/2.280` T4, `398/398` T5) |
| UE 5.9 Automation | `-ExecCmds="Automation RunTests OceanSurvival; Quit"` | **3 / 3 PASS** (`Content.Required`, `ControlRig.Fingers`, `Geometry.Buffers`; `EXIT CODE: 0`) |

---

## 4. So sánh hiệu năng thực tế (Mac M1 Pro · Metal SM6 · v16 → v19)

Đo chuẩn hóa tuần tự trên `/Engine/Maps/Entry` theo `Docs/Task5/bench-views.txt` (2 lượt × 3 góc `Walk`, `Brook`, `Shore`, bỏ 12 khung đầu, đo 40 khung/lượt = 80 mẫu/góc, **`0` lỗi/cảnh báo shader**). Dữ liệu đầy đủ: [frame-times.csv](frame-times.csv).

| Phiên bản & Chế độ (`F7`) | Độ phân giải | Đường mòn (`Walk`) Trung vị / P95 | Ven suối (`Brook`) Trung vị / P95 | Mép biển (`Shore`) Trung vị / P95 | FPS trung vị quy đổi | So với v16 |
|---|---|---:|---:|---:|---:|---:|
| *v16 cũ* (Điện ảnh · 98.990 m² · 2.023 cây · 25 ô cỏ) | 1920 × 1080 | 123,21 / 136,77 ms | 131,02 / 146,10 ms | 110,19 / 129,84 ms | 7,6 – 9,1 FPS | Mốc gốc |
| *v17* · Hiệu năng `F7` (98.990 m² · 2.870 cây · 25 ô cỏ) | 1920 × 1080 | 28,75 / 40,08 ms | 29,22 / 41,46 ms | 27,01 / 38,70 ms | 34,2 – 37,0 FPS | Nhanh hơn 4,1–4,5× |
| *v18* · Cân bằng (192.779 m² · 5.760 cây · 49 ô cỏ) | 1920 × 1080 | 64,08 / 74,08 ms | 65,53 / 80,08 ms | 56,47 / 72,67 ms | 15,3 – 17,7 FPS | Nhanh hơn 1,95–2,0× |
| *v18* · Hiệu năng `F7` (192.779 m² · 5.760 cây · 49 ô cỏ) | 1920 × 1080 | 31,19 / 42,41 ms | 29,88 / 42,29 ms | 28,28 / 39,48 ms | 32,1 – 35,4 FPS | Nhanh hơn 3,9–4,4× |
| **v19 · Cân bằng (Mặc định · Bản đồ lá 2K + Bóng lá VSM + 8.787 cây + 49 ô cỏ)** | **1280 × 720** | **64,67 / 77,32 ms** | **65,52 / 78,54 ms** | **57,57 / 72,51 ms** | **15,3 – 17,4 FPS** | **Nhanh hơn 1,6–1,8×** |
| **v19 · Cân bằng (Mặc định · Bản đồ lá 2K + Bóng lá VSM + 8.787 cây + 49 ô cỏ)** | **1920 × 1080** | **65,52 / 77,42 ms** | **66,99 / 80,57 ms** | **58,36 / 72,66 ms** | **14,9 – 17,1 FPS** | **Nhanh hơn 1,9–2,0×** |
| **v19 · Hiệu năng (`F7` Mode 0 · Bản đồ lá 2K + Bóng lá VSM + 8.787 cây + 49 ô cỏ)** | **1280 × 720** | **32,56 / 44,39 ms** | **30,98 / 43,16 ms** | **28,91 / 40,32 ms** | **30,7 – 34,6 FPS** | **Nhanh hơn 3,3–3,6×** |
| **v19 · Hiệu năng (`F7` Mode 0 · Bản đồ lá 2K + Bóng lá VSM + 8.787 cây + 49 ô cỏ)** | **1920 × 1080** | **32,72 / 42,07 ms** | **30,94 / 43,17 ms** | **29,10 / 40,62 ms** | **30,6 – 34,4 FPS** | **Nhanh hơn 3,8–4,2×** |

### Ghi chú & Giới hạn
- Dù bổ sung thêm **+3.027 cây rừng** (`5.760 → 8.787`), hai bộ texture thực vật 2K (`TropicalLeaf19` & `CanopySpray19`), bóng đổ 24 lá VSM và nâng cấp hình học lá cong 3D, chi phí khung hình thực tế chỉ tăng `~1,0–1,8 ms` so với v18 nhờ tối ưu `HillFar` chân trời, shared sampler và `Nanite PreserveArea`.
- Đã kiểm chứng trực tiếp trên **macOS Apple M1 Pro (UE 5.9 Metal SM6)**; chưa có máy Windows DX12 / GPU rời RTX để đo trực tiếp mức khung hình trên PC.
