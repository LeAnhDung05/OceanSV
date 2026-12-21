# Ocean Survival • Cách giao việc cho hai ứng dụng

Giải nén Ocean_UE5 cạnh thư mục dự án. Đừng thả ảnh và tài liệu vào Content. Mở dự án trong ứng dụng có quyền truy cập mã và Unreal Editor. Cho hai AI đọc gói này. Nếu app chỉ nhận văn bản, dán nội dung từng tệp kèm các ảnh chỉ định. Không cần gửi hết 18 ảnh trong một lượt.

## Bốn lượt làm việc

1. Astra 6.3 → “Đọc 01_ASTRA.md và thực hiện trên bản thử của Ocean Survival. Xuất A0.md cùng ảnh gốc của cảnh thử. Chỉ ghi những gì đã xác minh.”
2. Neon 4 → “Đọc 02_NEON.md và A0.md vừa nhận. Làm bộ mẫu tre, lá, đất, đá trong phạm vi được giao. Bàn giao N1.md và các tệp nguồn thật.” Gửi kèm bộ nguồn cần sửa, ảnh A0 và ảnh đối chiếu. Chờ Neon đóng tài sản trong Editor trước khi đồng bộ.
3. Astra 6.3 → “Đọc 03_TICH_HOP.md, A0.md và N1.md. Tích hợp bộ mẫu, chụp từng bước và đo hiệu năng. Xuất A2.md cùng bằng chứng.” Nếu N1 chỉ có kế hoạch, không coi đó là tài sản đã hoàn tất.
4. Neon 4 → “Đọc 04_NGHIEM_THU.md. Duyệt độc lập A0, N1, A2 và ảnh hoặc video thật. Trả kết quả theo từng tiêu chí, chỉ mở lại phần bị trượt.” Sau đó giao từng mục trong 05_CANH_TIEP_THEO.md cho đúng người.

## Cách chuyển tệp

- Chung thư mục dự án → dùng một thư mục trao đổi Work/VisualPilot nằm ngoài Content. Dùng phiên bản lưu hoặc nhánh riêng. Astra ghi bản đồ, cài đặt thử và logic sinh cảnh. Neon chỉ ghi các tệp trong danh sách A0 giao. Không để hai ứng dụng đồng thời lưu cùng gói UE, kể cả External Actors.
- Hai máy hoặc thư mục độc lập → chuyển A0, ảnh, tài sản nguồn được phép chia sẻ và phiên bản nền cho Neon. Chuyển lại N1, tệp nguồn và texture, hoặc một thay đổi có kiểm soát kèm phụ thuộc. Với tài sản UE dùng Migrate và kiểm tra phiên bản, đường dẫn, plug-in. Không kéo riêng một .uasset thiếu phụ thuộc. Astra giữ quyền tích hợp.
- Nếu cả hai chỉ chat → yêu cầu tạo hướng dẫn từng nút và mã nguồn có thể chạy tại máy có UE hoặc Blender. Không ứng dụng nào có thể xác nhận kết quả trong game nếu không mở được dự án và xem ảnh chụp. Không gửi khóa, mật khẩu hoặc tài sản bên thứ ba ra ngoài khi chưa có quyền.

## Tài liệu đi kèm

06_BAN_GIAO.md là mẫu tạo A0, N1, A2 và hồ sơ duyệt. Refs chứa 18 ảnh gốc theo tên. Tools gồm công cụ xuất danh sách mesh chọn trong UE và kiểm tra kích thước hai ảnh PNG. Xem Tools/README.md trước khi chạy. Không có plug-in tự cài hay thay đổi cấu hình toàn dự án.
