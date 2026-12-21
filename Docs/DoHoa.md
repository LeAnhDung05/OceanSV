# Đồ họa V0.5 · Nắng rừng Thác Mây

## Xem trước

Các ảnh dưới đây được dựng ngoại tuyến bằng Blender 5.1 và Cycles. Chúng dùng thư viện mô hình của game cùng các điểm lấy mẫu từ mã C++ tính địa hình, sóng và vị trí cây. Blender có hệ thống ánh sáng, vật liệu, bầu trời, cách lấy mẫu và khử nhiễu riêng. Ảnh dùng để kiểm tra bố cục, hình khối và tỷ lệ. Độ bóng, bọt sóng, bóng đổ, màu sắc và chi tiết trong Unreal cần được xem lại trên máy UE5.

[So sánh với v0.4 bằng thanh trượt](Preview/ThacMay.html) · [Xem video 4 giây có âm thanh](Preview/NangRung.mp4)

![Nắng xiên và bóng lá trên đường tới thác](Preview/Bua.png)

![Hai tay đỡ thân giáo](Preview/Giao.png)

[Quan sát rìu](Preview/NangRung.png) · [Ôm quả dừa](Preview/Dua.png) · [Cầm xiên đồ nướng](Preview/DoNuong.png)

Video dùng 96 mẫu camera, tay và rìu ở 24 hình mỗi giây. Mã C++ cung cấp đường đi, chuyển động tay và âm thanh. Blender dựng gió trên cây gần, sóng và các dải thác bằng phép tính tương ứng với shader. Ảnh tĩnh được xuất sau lượt tinh chỉnh cuối ở dương xỉ, rễ và giọt bắn. Video có ít chi tiết hơn các ảnh tĩnh. Vòng nước do bước chân cần kiểm tra trong Unreal. [Video v0.4](Preview/ThacMay.mp4) vẫn có trong thư mục để đối chiếu.

Ảnh đối chiếu từ các bản trước gồm [tay cầm rìu trên biển](Preview/lagoon.png), [người sống sót](Preview/traveller.png), [rừng tre](Preview/walk.png), [rừng quế](Preview/cinnamon.png) và [góc nhìn toàn thân](Preview/Explorer.mp4).

## Thành phần sử dụng khi chạy

- **Biển** dùng năm thành phần sóng cùng đạo hàm giải tích. Lưới 169 × 169 đỉnh tập trung quanh người chơi. Màu, độ trong, bọt biển và phản xạ thay đổi theo độ sâu và góc nhìn. Gợn nhỏ được tính theo tọa độ cố định trong thế giới. Mặt biển, bè, cá và điểm chuyển giữa bơi và lặn dùng chung hàm độ cao.
- **Bờ và bầu trời** pha trộn vật liệu cát, nền rừng và đá theo độ cao, độ dốc. Bờ cát ướt tối và bóng hơn. Lớp mây chuyển động theo đồng hồ của game. Cường độ ánh sáng thay đổi theo giờ.
- **Đảo Bình Minh và Mỏm Đá** có các đỉnh đá vôi, khe núi, đá phủ rêu và thảm thực vật phân bố theo cao độ, độ dốc và từng cụm. Sương dày hơn vào lúc mặt trời thấp và khi đi lên cao. Đảo San Hô giữ dáng đồi thấp. Gờ đá và nền đất cùng dùng hàm độ cao với va chạm, hải đồ và vị trí trồng cây.
- **Thác Mây** có độ chênh khoảng 25 m. Suối trên đảo Bình Minh chảy qua ba đoạn ghềnh xuống biển. Đáy, bờ, độ sâu và vùng nước lội được lấy từ cùng một hàm. Mặt nước dùng 69.975 đỉnh gồm lòng suối, 27 dải nước rơi, 20 cụm bụi nước và 448 giọt bắn. Tọa độ vật liệu trên thác dùng thời gian rơi. Ánh sáng xuyên tán cây dùng [sương thể tích của Unreal](https://dev.epicgames.com/documentation/en-us/unreal-engine/volumetric-fog-in-unreal-engine?application_version=5.6).
- **Lòng suối** dùng thời gian nước đi qua từng đoạn, lấy từ độ dốc và bề rộng lòng dẫn. Bề mặt nhấp nhô và phản xạ theo góc nhìn. Ánh sáng hội tụ trên đáy nông. Bọt nước xuất hiện ở ghềnh và quanh 272 tảng đá có khả năng chạm mặt nước. Hai vòng sóng gần nhất lưu tọa độ bước chân, thời điểm và lực tiếp đất. Chuyển động nước và giọt bắn dùng công thức giải tích trên GPU. Chưa có mô phỏng thể tích chất lỏng.
- **Ánh sáng và gió** dùng bốn vùng bóng đổ động và [che khuất tia sáng](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-light-shafts-in-unreal-engine?application_version=5.6). Mật độ sương và tán xạ thay đổi theo độ cao, thời gian và khoảng cách đến suối. [Vật liệu lá hai mặt](https://dev.epicgames.com/documentation/en-us/unreal-engine/shading-models-in-unreal-engine?application_version=5.6) điều chỉnh ánh sáng truyền qua phiến và gân lá. Độ uốn tăng theo độ cao và thay đổi theo loài. Mép lá rung nhanh hơn cành. Cùng một hàm gió điều khiển độ lớn của tiếng xào xạc ở vị trí người chơi.
- **Thảm rừng** có 215 bụi tre, 224 cây quế, 710 cây tầng cao khác, 1.795 bụi cây trên sườn núi và 383 cây dừa có thể khai thác. Rễ nổi, dây leo, lá ráy, dương xỉ, hoa và lá rụng tạo các lớp thấp. Hai bên suối có đá ướt, rêu, sỏi và các khoảng trống đón sáng. Các khối đá lớn cản đường. Tre và quế có tên khi đến gần, hiện chưa cho nguyên liệu.
- **Độ chi tiết** tính từ tâm ô 28 m. Các ngưỡng vào và ra là 32 và 38 m cho lớp gần nhất, 55 và 63 m cho vùng chi tiết vừa. Ngoài khoảng 231 m giữ thân cây lớn, tán rừng và vách đá. Tại bãi xuất phát có 2.782.562 tam giác thực vật trước khi loại các ô ngoài góc nhìn. Số lượng tăng trong rừng. Cần đo hiệu năng và bộ nhớ trên PC.
- **Góc nhìn thứ nhất** tính nhịp dựa trên quãng đường thực tế. Tay và vật cầm dùng cùng phép biến đổi quanh cổ tay. Hướng ngắm phản hồi trực tiếp. Khi đổi hướng, tay đi theo chậm hơn một chút. Camera có nhịp thở, độ nghiêng nhẹ, phản ứng tiếp đất, độ rộng góc nhìn tăng từ 90° lên tối đa 92,8° khi chạy và giảm nhịp bước khi lội suối. Gần thác, tay và vật liệu vải có hiệu ứng ướt.
- **Bàn tay** có năm tư thế. Ngón và móng được đặt theo mặt tiếp xúc của từng vật. Giáo và dừa dùng lưới hai tay chung khi ở góc nhìn thứ nhất. Giữ F để quan sát đồ. Tư thế chuyển về bình thường khi chạy nhanh hoặc thao tác. Khi dùng hết phần thức ăn cuối cùng, động tác ăn tiếp tục trong 0,79 giây. Ở góc nhìn thứ ba, người chơi vẫn cầm đồ bằng một tay.
- **Nhân vật** là người sống sót trưởng thành mang ba lô, áo đi rừng, khăn cổ, quần túi hộp và ủng. Phím J điều khiển nón lá. Góc thứ nhất giữ hai tay và các tư thế cầm đồ. Góc thứ ba dùng tối đa 17 phần lưới với phép quay khớp tại vai, khuỷu, cổ tay, hông, gối, cổ chân và đầu. Bàn chân lấy mẫu nền tại gót và mũi. Cử động thay đổi khi di chuyển, nhảy, vung rìu, đâm giáo, bơi và đứng trên bè. Vải và da sẫm lại khi ướt.
- **Máy quay** mặc định ngang tầm mắt. V đổi góc nhìn, Alt trái và chuột xoay quanh nhân vật, con lăn điều chỉnh khoảng cách từ 2,35 đến 4,95 m. Camera lùi ngắn lại gần vách, thân cây, nước hoặc nhà và chuyển về tầm mắt khi quá sát. F6 lần lượt ẩn giao diện rồi ẩn cả nhân vật và dụng cụ.
- **Giới hạn** gồm khớp nối cứng, biểu cảm khuôn mặt cố định, nhiều cây dùng chung lưới và các lá lớn ở xa. Chưa có mô phỏng vải hoặc tóc, chuyển động thu bằng thiết bị hay xác minh hình ảnh trong Unreal. Có thể gặp xuyên hình khi đứng trên dốc lớn, trong bụi cây hoặc khi vung dụng cụ gần chướng ngại vật.

## Mã và tài nguyên

| Tệp hoặc thư mục | Nội dung |
|---|---|
| `Content/Art/Island.osm` | Thư viện nhị phân OSM2 gồm 63 mô hình. Có sẵn trong gói mã nguồn. |
| `Content/Art/Surfaces` | Năm bộ vật liệu với 15 ảnh màu, pháp tuyến DirectX và độ nhám. |
| `Source/OceanSurvival/Core/Flora.h` | Phân bố cây và liên kết cây dừa với vật phẩm. |
| `Source/OceanSurvival/Core/Stream.h` | Mặt cắt suối, cao độ, ghềnh, độ dốc và vùng lội nước. |
| `Source/OceanSurvival/Visuals/Flow.h` | Mặt nước, các dải thác và bụi nước. |
| `Source/OceanSurvival/Visuals/FirstPerson.h` | Nhịp đầu, tay, công cụ và chuyển động theo quãng đường. |
| `Source/OceanSurvival/Visuals/Soundscape.h` | Âm thanh bờ biển, suối, thác và tiếng chân. |
| `Tools/Visuals/rainforest.py` | Cây rễ nổi, lá ráy, dương xỉ, dây leo, đá và sỏi. |
| `Tools/Visuals/explorer.py`, `highlands.py` | Tạo nhân vật, trang bị và cây miền núi. |
| `Source/OceanSurvival/Visuals/Explorer.h` | Tư thế, bước chân, máy quay và giới hạn gần vật cản. |
| `Source/OceanSurvival/Visuals/IslandArt.h` | Kiểm tra và đọc lưới, lấy mẫu sóng. |
| `Source/OceanSurvivalEditor/IslandMaterials.cpp` | Tạo texture và đồ thị vật liệu khi chuẩn bị dự án. |
| `Source/OceanSurvivalEditor/Shading` | Mã HLSL cho nước, bờ cát, bề mặt, gió và mây. |

`ChoiThu.bat` gọi `OceanPrepare` trước khi mở game. Vật liệu mới gồm M_Tropics05, M_Leaves05, M_Coast05 và M_Flow05. Các vật liệu bản cũ được giữ riêng. Trình tạo bỏ qua tệp .uasset đã tồn tại. Nếu thay đổi HLSL sau lần tạo đầu tiên, lưu riêng mọi chỉnh sửa thủ công rồi đổi tên vật liệu tương ứng trước khi chạy lại trình tạo. Không cần Blender, Python hoặc glslang để khởi chạy game bằng Unreal.

### Tạo lại tài nguyên khi phát triển

Từ thư mục gốc, dùng Python 3 với NumPy để tạo lại mô hình. Bước này sẽ thay thế `Content/Art/Island.osm`. Mã đọc dữ liệu khớp trong mô hình GLB, điều chỉnh từng đốt ngón tay, làm mịn lưới và xuất các tư thế cùng trang bị trong hệ tọa độ camera của game.

```sh
python3 Tools/Visuals/bake.py
```

Để dựng ảnh so sánh trên macOS, các lệnh sau dùng công cụ lấy mẫu C++ và Blender. Có thể thay `falls` bằng `gorge`, `forest`, `brook`, `traveller`, `walk` hoặc `lagoon`. Với `falls`, thêm `--sequence` cuối lệnh Blender để xuất 96 khung hình góc nhìn thứ nhất. Tệp `falls.pcm` là âm thanh mono 22.050 Hz dạng s16le. Nếu có ảnh môi trường Cloud Layers 2K HDR tại `$OUT/cloud_layers_2k.hdr`, Blender dùng ánh sáng đó. Nếu thiếu ảnh, công cụ dùng bầu trời mô phỏng.

```sh
OUT="$(mktemp -d)"
clang++ -std=c++20 -O2 -ISource/OceanSurvival Source/OceanSurvival/Core/*.cpp \
  Tools/Visuals/SampleWorld.cpp -o "$OUT/sample"
"$OUT/sample" "$OUT"
/Applications/Blender.app/Contents/MacOS/Blender --background --factory-startup \
  --python-exit-code 1 --python Tools/Visuals/preview.py -- "$OUT" falls 26 1728 --item=Axe --sun=-.32
```

Các lựa chọn dựng ảnh khác gồm `forest 24 1536 --item=Hammer --sun=.37`, `brook 19 1440 --item=Spear --sun=-.39`, `gorge 14 1152 --item=Coconut --sun=-.32` và `rapids 14 1152 --item=Cooked --sun=-.32`. Trên Mac có thể thêm `--metal` để dùng GPU. Đoạn phim dùng `falls 4 768 --sequence`.

Sau khi xuất chuỗi khung hình bằng Blender, có thể ghép bằng FFmpeg.

```sh
ffmpeg -framerate 24 -i "$OUT/falls-%03d.png" -f s16le -ar 22050 -ac 1 \
  -i "$OUT/falls.pcm" -c:v libx264 -crf 16 -pix_fmt yuv420p -c:a aac \
  -movflags +faststart "$OUT/NangRung.mp4"
```

## Nguồn

Năm bộ vật liệu [Coast Sand 05](https://polyhaven.com/a/coast_sand_05), [Forest Floor](https://polyhaven.com/a/forest_floor), [Palm Tree Bark](https://polyhaven.com/a/palm_tree_bark), [Mossy Rock](https://polyhaven.com/a/mossy_rock) và [Fabric Pattern 05](https://polyhaven.com/a/fabric_pattern_05) từ Poly Haven theo CC0. Ánh sáng tham chiếu cho ảnh ngoài game dùng [Cloud Layers](https://polyhaven.com/a/cloud_layers) của Greg Zaal. UE5 sử dụng Sky Atmosphere và lớp mây động.

Phần đầu sử dụng dữ liệu [MakeHuman](https://static.makehumancommunity.org/about/license.html) theo CC0, có [ghi chú nguồn và phiên bản](../Content/Licenses/MakeHuman-Head.txt). Lưới gốc bàn tay đến từ [WebXR Input Profiles](https://github.com/immersive-web/webxr-input-profiles/tree/f4992299601614adbfefd398dc8e281556bb7444/packages/assets/profiles/generic-hand) theo [giấy phép MIT](../Content/Licenses/WebXR-Hand.txt). Thư mục `Content/Licenses` được cấu hình đi kèm bản Windows. Tranh menu tiếp tục dùng ba ảnh trích từ GDD người dùng cung cấp.
