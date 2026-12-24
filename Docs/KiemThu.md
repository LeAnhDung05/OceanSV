# Kiểm thử V0.5

## Phần đã chạy trên macOS

Mã mô phỏng sử dụng C++20. Các ca kiểm thử nằm trong `Tests/SurvivalTests.cpp`, `Tests/VisualTests.cpp` và `Tests/RavineTests.h`. Apple Clang 21 đã chạy thành công 23 nhóm bên dưới, kể cả khi bật AddressSanitizer và UndefinedBehaviorSanitizer.

| Nhóm | Nội dung kiểm tra |
|---|---|
| Bãi xuất phát | Nhặt dừa, ăn uống, không thể chế tạo khi thiếu vật liệu, làm rìu, chặt ba nhát, tài nguyên mọc lại. |
| Sinh tồn | Nhảy, chạy, tiêu hao nước và thể lực, bơi, lặn, phục hồi oxy, chết đuối, hồi sinh, đồng hồ trong game. |
| Công trình và thực phẩm | Điều kiện cần búa, từ chối đặt bè trên cạn, không trừ đồ khi đặt lỗi, chống chồng lấn, nghỉ qua đêm, bắt cá, nướng và ăn. |
| Chuyến bè | Đóng bè, điều khiển, lưu khi đang chạy, tải lại, từ chối mẫu dữ liệu hỏng hoặc bị cắt, rời bè và ghi nhận đảo mới. |
| Chơi từ đầu | Từ túi trống, đi bộ nhặt tài nguyên, làm cả ba công cụ, chặt bốn cây, săn cua, nấu, dựng nhà, đóng bè và cập Đảo San Hô. Không cấp đồ hoặc thay đổi vị trí trực tiếp. |
| Biên và nhịp mô phỏng | So sánh di chuyển ở 30 và 120 bước mỗi giây, biên đại dương, vị trí xây ngoài biên, dừng khi chết và tiếp tục sau hồi sinh. |
| Mô hình | Đọc 63 lưới, kiểm tra chỉ số, dữ liệu lỗi và vị trí tay cùng dụng cụ trong góc nhìn. |
| Thảm thực vật | Đối chiếu cây dừa với nguồn tài nguyên, kiểm tra thân cây lớn, vị trí trên mặt đất và số tam giác. |
| Rừng núi | Kiểm tra 215 bụi tre, 224 cây quế và 1.795 bụi cây trên sườn núi, mức chi tiết xa, vùng trống và cao độ khi đọc bản lưu. |
| Toàn thân | 720 tư thế, các trục quay trực chuẩn, khớp nối, nón, hai bàn tay cùng năm vật cầm được. |
| Đặt chân | Kiểm tra gót và mũi hai ủng trên một sườn dốc, sai số cho phép 5,5 cm. |
| Camera | Kiểm tra bãi cát, bên trong nhà, mặt nước và khi lặn. |
| Đại dương | 8.192 vị trí và thời điểm, đối chiếu độ cao, đạo hàm theo hai trục, vùng bọt và phạm vi lưới biển. |
| Suối và thác | 69.975 đỉnh, 27 dải nước rơi, 20 cụm bụi nước và 448 giọt bắn, kiểm tra pháp tuyến, độ cao, lòng suối và hai bờ. |
| Lội suối | Đi từ bãi xuất phát đến chân thác bằng mô phỏng, không dịch chuyển nhân vật trực tiếp. Khoảng 33 giây mô phỏng. Kiểm tra ngăn xây trong lòng suối. |
| Chuyển động góc thứ nhất | So nhịp bước ở 30 và 120 Hz, kiểm tra quán tính cổ tay, phản ứng tiếp đất, dừng lại và vị trí giữ đồ. |
| Âm thanh | Lấy 44.100 mẫu, xác nhận có tiếng bước lội nước, không chạm ngưỡng cắt. |
| Lá hai mặt | Tách 24 phần lưới lá, bảo toàn số tam giác, cố định gốc và giữ pha gió khi đổi mức chi tiết. |
| Dòng chảy | Kiểm tra thời gian di chuyển dọc suối, vận tốc, 272 vị trí đá và dữ liệu phóng giọt nước. |
| Gợn sóng | Đặt chân, đứng yên, tiếp đất, đặt lại trạng thái khi tải về thời điểm cũ. |
| Cầm đồ | Năm tư thế, 600 mẫu chuyển động, độ dài tương đối giữa hai tay, tiêu đồ ăn và trạng thái lưu. |
| Vật cản | Thu tay trước vách nhà, giữ nguyên khi hướng vào cửa, trở về tư thế cũ khi rời vách. |
| Gió | So sánh cường độ gió tại hai vị trí gần nhau và kiểm tra biên độ qua thời gian. |

Chạy `python3 Tests/check-grips.py` với NumPy để kiểm tra thêm bảy bàn tay trên năm vật cầm. Kiểm tra các đỉnh, trung điểm cạnh và trọng tâm tam giác của lưới đã xuất so với mặt trụ hoặc mặt bầu dục lý tưởng của phần nắm. Độ lấn sâu nhất trong các điểm lấy mẫu khoảng 0,196 mm ở búa. Phép thử chưa bao phủ mọi điểm trên mặt lưới hay va chạm với từng chi tiết trang trí.

Đối chiếu riêng bằng gói V0.3 cho thấy cả 1.096 nguồn tài nguyên giữ nguyên thứ tự, loại, tọa độ và pha. Ở tọa độ (−109, −75), cao độ của người chơi khi tải được điều chỉnh từ 21,59 m xuống 7,25 m, vẫn giữ rìu, lượng gỗ, thời gian mọc lại và số nhát đã chặt. Đây là phép thử dữ liệu mô phỏng OSV1, chưa thử tệp SaveGame do Unreal ghi ra đĩa.

Mã HLSL đã được kiểm tra độc lập bằng glslang với 23 đầu ra, gồm 21 đầu ra pixel và hai đầu ra đỉnh. Chạy `python3 Tests/check-shaders.py` với glslang trên PATH hoặc biến môi trường `GLSLANG` trỏ tới công cụ. Phép thử này chưa thể xác nhận trình biên dịch vật liệu Unreal, DirectX hoặc hình ảnh trong game.

Lượt đi tự động mất khoảng 77 giây thời gian mô phỏng. Các thao tác được gửi trực tiếp vào logic game, bỏ qua thời gian đọc menu và tìm đường của người chơi. Đây không phải phép đo thời lượng trải nghiệm hay hiệu năng đồ họa.

Chạy lại trong thư mục gốc trên macOS bằng hai lệnh sau.

```sh
./Scripts/test-core.sh
./Scripts/test-core.sh -fno-exceptions -fno-rtti -Wshadow -fsanitize=address,undefined -fno-omit-frame-pointer
```

Trên Windows có thể chạy `Scripts\test-core.bat` trong **x64 Native Tools Command Prompt for VS 2022**.

## Kiểm tra giao diện trong Unreal 5.9

Sau khi biên dịch `OceanSurvivalEditor`, chạy lệnh sau trong Command Prompt tại thư mục gốc. Đặt `UE_ROOT` trỏ đến thư mục UE 5.9 trên máy.

```bat
"%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%CD%\OceanSurvival.uproject" -game -OceanStills -OceanHubViews -OceanOriginalGrove -AsyncTextureCompilation=0 -RenderOffscreen -windowed -ResX=1600 -ResY=900 -NoSound -unattended -nop4 -nosplash -NoLiveCoding -NoScreenMessages
```

Game đọc [danh sách cảnh](../Tests/HubViews.txt) và ghi ảnh vào `Saved\HubViews`. Mỗi lần chạy thay thế ảnh cùng tên. Các cảnh dùng dữ liệu thử riêng và không ghi vào ô lưu của người chơi.

- So sánh `FirstDay`, `Warning` và `Overview` để kiểm tra danh sách 4, 5 và 6 điểm đến, ôxy, thông báo và bộ đếm FPS.
- Đối chiếu đường đi, ký hiệu hướng bắc, tỷ lệ 100 m và mũi tên người chơi ở `Overview`, `Chart` và `Offshore`.
- Khi chơi thử, mở **I**, chọn một điểm khác điểm đã ghim rồi nhấn **M**. Hải đồ phải giữ điểm đang chọn. Nhấn **R** để bỏ ghim và **E** để ghim điểm mới. Kiểm tra cả chuột và phím khi đổi kích thước cửa sổ.
- Trong **Tab**, rê chuột từ một ô vật phẩm xuống nút sử dụng. Tên và tác dụng của món đang xem phải khớp với nút.

## Phần cần chạy trên Windows với Unreal 5.6

Các bước sau chưa được chạy trên máy phát triển.

1. Đóng Unreal Editor. Chạy `Scripts\UE5.bat test` ở thư mục gốc. Xem báo cáo trong `Saved\TestReport`. Hai ca Unreal Automation kiểm tra tài nguyên bắt buộc, chỉ số và dữ liệu đỉnh của lưới địa hình, mô hình và sóng. NullRHI không xác minh hình ảnh hiển thị.
2. Chạy `ChoiThu.bat`. Kiểm tra menu, dấu tiếng Việt, nhận chuột, hướng nhìn, vị trí nhân vật và điểm nhặt dừa. Thử 1280 × 720 và 1920 × 1080. Nhấn H, Tab, M và P để kiểm tra từng màn hình.
3. Chơi theo [chuyến đi đầu tiên](../README.md#chuyến-đi-đầu-tiên). Thử đặt nhà lên cây, hủy bằng Q và kiểm tra lượng gỗ không đổi. Thử đi qua cửa, nghỉ đến sáng và hồi sinh tại nhà.
4. Kiểm tra chỗ tiếp giáp cát và sóng, màu nước khi lặn, tầm nhìn ban đêm, bóng cây, tiếng sóng, màu xem trước công trình và vật dụng cầm tay.
5. Lưu bằng F5 khi đang đi bè. Đóng trò chơi, mở lại và chọn C. Kiểm tra hướng, tốc độ, vị trí, túi đồ, tài nguyên đã thu hoạch và nhà cũ. Dùng F9 sau khi xuống bè để kiểm tra khôi phục.
6. Bật F3, ghi GPU, CPU, độ phân giải, FPS trung bình và hiện tượng khựng tại bãi xuất phát, trong rừng, khi chặt cây và trên biển. Đo riêng bản đóng gói. Không suy ra FPS từ tốc độ kiểm thử C++.
7. Chạy `DongGoi.bat`, sao chép toàn bộ thư mục `Builds\Windows` tới máy thử và mở `OceanSurvival.exe`. Xác nhận vào game được, hải đồ và vật liệu được đóng gói đủ, cả lưu lẫn tải hoạt động.

8. Đổi góc nhìn bằng V, kiểm tra J, Alt trái và con lăn. Thử nhảy, chạy chéo, đi lùi, chặt dừa, cầm giáo khi bơi và đi qua cửa nhà. Kiểm tra chuyển góc nhìn ở thân cây, độ bám chân và xuyên hình trên bờ dốc, nón ẩn dưới nước, công cụ không bị vẽ hai lần. Kiểm tra tên loài khi đứng gần tre hoặc quế. Dùng F6 để chụp cả hai góc.

9. Ở góc thứ nhất đi theo hướng 140° khoảng 25 m đến suối. Kiểm tra ghềnh, độ ướt hai bờ, lối lên Thác Mây trên hải đồ, hướng dòng chảy, bóng cây trong sương và âm thanh khi vào nước. Thử nhìn từ cả trên đỉnh lẫn chân thác để phát hiện lỗi sắp xếp lớp trong suốt. So sánh cảm giác điều khiển và tốc độ khung hình ở biển với trong rừng.

10. Thử lần lượt năm phím 1–5 với đủ đồ trong túi, giữ F rồi thả. Kiểm tra tay trái trên giáo và dừa, góc cổ tay khi vung búa, cú đâm, chạy, tiến sát cây, nhảy, lội suối, ăn phần cuối và đổi món. Kiểm tra ở tỷ lệ 16:9, 16:10 và 21:9.

11. Từ bờ suối nhìn ngược nắng dưới tán cây. So bóng lá, gân lá, độ rung cành tre và thân quế. Kiểm tra bọt quanh đá, gợn sóng ở hai bước chân gần nhất và giọt nước dưới chân thác. Khi tạm dừng, đồng hồ vật liệu phải dừng. Đo riêng chi phí bóng, sương và vật liệu trong suốt trên GPU.

Nếu gặp lỗi biên dịch, xem dòng lỗi đầu tiên trong cửa sổ chạy. Nhật ký Unreal nằm trong `Saved\Logs`. Nếu không tìm thấy engine, kiểm tra biến `UE_ROOT` có trỏ tới thư mục chứa thư mục con `Engine` hay không.
