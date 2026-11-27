/** ANCHOR - Danh sách liên kết đơn (llist) cho hệ thống UEDP
 * @file llist.h
 * @author Shang Huang
 * @version 0.1
 * @date 2026-07-07
 * @copyright MIT License
 * @attention Thư viện không có cơ chế khóa. Không dùng chung một danh sách
 *            hoặc một pool giữa ISR và task, hoặc giữa hai task, khi chưa có
 *            bảo vệ bên ngoài
 */
#ifndef LLIST_H
#define LLIST_H

#include <stdbool.h>
#include <stdint.h>

// ANCHOR - Giá trị trả về khi thao tác thành công
#define RET_LLIST_OK (0x01)
// ANCHOR - Giá trị trả về khi thao tác thất bại
#define RET_LLIST_NG (0x00)

/** ANCHOR - Cấu trúc một node của danh sách liên kết
 * @attention Các trường là nội bộ thư viện, chỉ truy cập qua các hàm llist_*
 */
typedef struct llist_node_t {
	// ANCHOR - Con trỏ đến dữ liệu do người gọi quản lý
	void *data;
	// ANCHOR - Con trỏ đến node tiếp theo, NULL nếu là node cuối
	struct llist_node_t *next;
} llist_node_t;

/** ANCHOR - Cấu trúc pool chứa các node còn trống
 * @attention Mảng node do người gọi cấp phát. Trường free là nội bộ thư viện
 */
typedef struct llist_pool_t {
	// ANCHOR - Đầu danh sách các node còn trống, NULL nếu pool hết node
	llist_node_t *free;
} llist_pool_t;

/** ANCHOR - Cấu trúc quản lý một danh sách liên kết
 * @attention Các trường là nội bộ thư viện, chỉ truy cập qua các hàm llist_*
 */
typedef struct llist_t {
	// ANCHOR - Node đầu tiên, NULL nếu danh sách rỗng
	llist_node_t *head;
	// ANCHOR - Node cuối cùng, NULL nếu danh sách rỗng
	llist_node_t *tail;
	// ANCHOR - Số node đang có trong danh sách
	uint32_t size;
	// ANCHOR - Pool mà danh sách lấy node từ đó và trả node về đó
	llist_pool_t *pool;
} llist_t;

/** ANCHOR - Khởi tạo pool từ mảng node do người gọi cấp phát
 * @attention Gọi lại trên pool đang dùng sẽ làm mất các node đang được cấp
 * @note Một pool có thể gắn với nhiều danh sách để dùng chung số node
 * @param pool: Con trỏ đến pool cần khởi tạo
 * @param nodes: Mảng node, phải tồn tại suốt thời gian pool được dùng
 * @param count: Số phần tử trong mảng nodes
 * @return RET_LLIST_OK nếu thành công, RET_LLIST_NG nếu pool hoặc nodes là
 *         NULL, hoặc count bằng 0
 */
uint32_t llist_pool_init(llist_pool_t *pool, llist_node_t *nodes, uint32_t count);

/** ANCHOR - Khởi tạo danh sách rỗng gắn với một pool
 * @attention Không trả node về pool. Nếu danh sách đang có node, gọi llist_clear trước
 * @param list: Con trỏ đến danh sách cần khởi tạo
 * @param pool: Con trỏ đến pool mà danh sách sẽ dùng
 */
void llist_init(llist_t *list, llist_pool_t *pool);

/** ANCHOR - Xóa toàn bộ node khỏi danh sách và trả chúng về pool
 * @param list: Con trỏ đến danh sách cần xóa
 */
void llist_clear(llist_t *list);

// ANCHOR - Trả về true nếu danh sách rỗng hoặc list là NULL
bool llist_is_empty(llist_t *list);

/** ANCHOR - Thêm data vào cuối danh sách, bỏ qua nếu data đã có trong danh sách
 * @note Kiểm tra trùng bằng so sánh con trỏ, không so sánh nội dung
 * @param list: Con trỏ đến danh sách cần thêm node
 * @param data: Con trỏ đến dữ liệu cần thêm
 * @return RET_LLIST_OK nếu data đã được thêm hoặc đã có sẵn,
 *         RET_LLIST_NG nếu list hoặc data là NULL, list chưa gắn pool, hoặc
 *         pool đã hết node
 */
uint32_t llist_append(llist_t *list, void *data);

/** ANCHOR - Xóa node đầu tiên có data trùng với tham số khỏi danh sách
 * @note Node bị xóa được trả về pool
 * @param list: Con trỏ đến danh sách cần xóa node
 * @param data: Con trỏ đến dữ liệu của node cần xóa
 * @return true nếu xóa thành công, false nếu list hoặc data là NULL hoặc
 *         không tìm thấy node
 */
bool llist_remove(llist_t *list, void *data);

#endif // LLIST_H
