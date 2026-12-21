# Hai tiện ích tùy chọn

## Xuất mô hình được chọn

Trong Unreal Editor đã có Python Editor Script Plugin sẵn sàng, dừng PIE rồi chọn một vài actor trong Outliner. Dùng chức năng Execute Python Script của Editor để chạy UE_Selected.py. Với phiên bản có console Python, cũng có thể dùng runpy theo ví dụ sau, thay đường dẫn trên máy.

    import runpy
    runpy.run_path(r"D:/Ocean_UE5/Tools/UE_Selected.py", run_name="__main__")

Xem Output Log và Saved/VisualPilot/selected_*.json. Script chỉ ghi báo cáo mới, không lưu asset. Dữ liệu gồm component Static Mesh, ISM/HISM thuộc actor đã chọn, đường dẫn mesh, slot vật liệu hiện có và số instance nếu lấy được. Chọn cả actor sinh ra nếu PCG tách ra actor khác. Không quét toàn bộ map, không đọc mesh động, không tìm parent, không thay thế phép thử trong PIE. Danh sách trống không chứng minh cảnh không có cây. API phải được đối chiếu với phiên bản UE tại máy. Nếu không có Python, chọn component và ghi thủ công các trường trong Details.

## Kiểm tra nhanh kích thước hai ảnh

Trong thư mục Ocean_UE5, dùng Python 3.8 trở lên, không cần cài gói ngoài.

    python Tools/check_pair.py Refs/V16_BeachSurf.png Refs/V17_BeachSurf.png

Trên macOS có thể dùng python3. Cặp mẫu trả mã 1 vì 1920 × 1080 khác 1280 × 720. Mã 0 chỉ xác nhận kích thước trùng, mã 2 báo lỗi đọc đầu ảnh. Công cụ chỉ đọc IHDR, không xác nhận toàn bộ tệp, nội dung, chất lượng, FOV, độ phân giải dựng bên trong hoặc FPS.
