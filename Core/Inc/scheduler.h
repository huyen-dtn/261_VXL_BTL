#ifndef INC_SCHEDULER_H_
#define INC_SCHEDULER_H_

#include <stdint.h>

#define SCH_MAX_TASKS           20U
#define NO_TASK_ID              0U

/* Cấu trúc dữ liệu chuẩn theo mục 4.1 của đề bài */
typedef struct {
    void (*pTask)(void);    // Con trỏ tới hàm task
    uint32_t Delay;         // Số tick còn lại (tương đối so với task đứng trước)
    uint32_t Period;        // Chu kỳ (tick), 0 = one-shot task
    uint8_t  RunMe;         // Cờ báo task sẵn sàng chạy
    uint32_t TaskID;        // Định danh duy nhất của task
} sTask;

/* Các hàm bắt buộc của Scheduler O(1) */
void     SCH_Init(void);
uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD);
uint8_t  SCH_Delete_Task(uint32_t taskID);
void     SCH_Update(void);          // Gọi trong ngắt timer (độ phức tạp O(1))
void     SCH_Dispatch_Tasks(void);  // Gọi trong while(1)

/* Hàm phụ trợ kiểm tra số lượng task đang hoạt động */
uint8_t  SCH_Get_Task_Count(void);

#endif /* INC_SCHEDULER_H_ */
