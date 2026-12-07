## Approach
- Read existing files before writing. Don't re-read unless changed.
- Thorough in reasoning, concise in output.
- Skip files over 100KB unless required.
- No sycophantic openers or closing fluff.
- No emojis or em-dashes.
- Do not guess APIs, versions, flags, commit SHAs, or package names. Verify by reading code or docs before asserting.

## README
- Khi thêm hoặc đổi tính năng: cập nhật mục "Tính năng" trong README.md cùng commit đó (đúng repo: app hay firmware).
- Commit phát hành ghi dạng `vX.Y: mô tả ngắn` để workflow `readme.yml` tự thêm vào mục "Lịch sử phiên bản". Không sửa tay khối giữa `<!-- CHANGELOG:START -->` và `<!-- CHANGELOG:END -->`.
