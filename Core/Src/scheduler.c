#include "scheduler.h"
#include <stddef.h>

/* Mảng lưu danh sách task sắp xếp theo thứ tự thực thi (Delta-list) */
static sTask    SCH_tasks_G[SCH_MAX_TASKS];
static uint8_t  SCH_count = 0U;
static uint32_t next_task_id = 1U;

/* Hàm nội bộ cấp phát TaskID không trùng lặp */
static uint32_t SCH_Generate_TaskID(void) {
    uint32_t id = next_task_id++;
    if (next_task_id == NO_TASK_ID) {
        next_task_id = 1U;
    }
    return id;
}

/* Hàm nội bộ chèn task vào danh sách Delta-list với TaskID cho trước */
static uint32_t SCH_Insert_Task_Internal(void (*pFunc)(void),
                                         uint32_t DELAY,
                                         uint32_t PERIOD,
                                         uint32_t taskID) {
    if ((pFunc == NULL) || (SCH_count >= SCH_MAX_TASKS)) {
        return NO_TASK_ID;
    }

    uint8_t idx = 0U;
    uint32_t rel_delay = DELAY;

    /* Tìm vị trí chèn và trừ dần Delay của các task đứng trước */
    while ((idx < SCH_count) && (rel_delay >= SCH_tasks_G[idx].Delay)) {
        rel_delay -= SCH_tasks_G[idx].Delay;
        idx++;
    }

    /* Dịch các task từ vị trí idx sang phải 1 ô */
    for (uint8_t j = SCH_count; j > idx; j--) {
        SCH_tasks_G[j] = SCH_tasks_G[j - 1U];
    }

    /* Ghi thông tin task mới vào vị trí idx */
    SCH_tasks_G[idx].pTask  = pFunc;
    SCH_tasks_G[idx].Delay  = rel_delay;
    SCH_tasks_G[idx].Period = PERIOD;
    SCH_tasks_G[idx].RunMe  = ( (idx == 0U) && (rel_delay == 0U) ) ? 1U : 0U;
    SCH_tasks_G[idx].TaskID = taskID;

    SCH_count++;

    /* Cập nhật lại Delay tương đối của task ngay phía sau (nếu có) */
    if ((idx + 1U) < SCH_count) {
        SCH_tasks_G[idx + 1U].Delay -= rel_delay;
    }

    return taskID;
}

void SCH_Init(void) {
    for (uint8_t i = 0U; i < SCH_MAX_TASKS; i++) {
        SCH_tasks_G[i].pTask  = NULL;
        SCH_tasks_G[i].Delay  = 0U;
        SCH_tasks_G[i].Period = 0U;
        SCH_tasks_G[i].RunMe  = 0U;
        SCH_tasks_G[i].TaskID = NO_TASK_ID;
    }
    SCH_count = 0U;
}

uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD) {
    uint32_t new_id = SCH_Generate_TaskID();
    return SCH_Insert_Task_Internal(pFunc, DELAY, PERIOD, new_id);
}

uint8_t SCH_Delete_Task(uint32_t taskID) {
    if ((taskID == NO_TASK_ID) || (SCH_count == 0U)) {
        return 0U;
    }

    uint8_t found_idx = SCH_MAX_TASKS;
    for (uint8_t i = 0U; i < SCH_count; i++) {
        if (SCH_tasks_G[i].TaskID == taskID) {
            found_idx = i;
            break;
        }
    }

    if (found_idx == SCH_MAX_TASKS) {
        return 0U; /* Không tìm thấy taskID */
    }

    /* Cộng trả lại Delay tương đối cho task đứng ngay sau (nếu xóa task chưa hết hạn) */
    if ((found_idx + 1U) < SCH_count) {
        SCH_tasks_G[found_idx + 1U].Delay += SCH_tasks_G[found_idx].Delay;
    }

    /* Dịch trái các phần tử phía sau */
    for (uint8_t j = found_idx; (j + 1U) < SCH_count; j++) {
        SCH_tasks_G[j] = SCH_tasks_G[j + 1U];
    }

    SCH_count--;
    SCH_tasks_G[SCH_count].pTask  = NULL;
    SCH_tasks_G[SCH_count].Delay  = 0U;
    SCH_tasks_G[SCH_count].Period = 0U;
    SCH_tasks_G[SCH_count].RunMe  = 0U;
    SCH_tasks_G[SCH_count].TaskID = NO_TASK_ID;

    /* Nếu task mới lên đầu danh sách có Delay == 0 thì bật cờ RunMe */
    if ((SCH_count > 0U) && (SCH_tasks_G[0].Delay == 0U)) {
        SCH_tasks_G[0].RunMe = 1U;
    }

    return 1U;
}

/* Hàm cập nhật gọi trong ngắt Timer mỗi 10 ms - Độ phức tạp O(1) */
void SCH_Update(void) {
    if (SCH_count == 0U) return;
    if (SCH_tasks_G[0].Delay > 0U) SCH_tasks_G[0].Delay--;
    if (SCH_tasks_G[0].Delay == 0U) SCH_tasks_G[0].RunMe = 1U;
}

/* Hàm điều phối gọi trong vòng lặp while(1) của main */
void SCH_Dispatch_Tasks(void) {
    /* Xử lý tất cả các task ở đầu danh sách đã đến hạn (bao gồm các task cùng thời điểm) */
    while ((SCH_count > 0U) && (SCH_tasks_G[0].RunMe > 0U)) {
        void (*pFunc)(void) = SCH_tasks_G[0].pTask;
        uint32_t period     = SCH_tasks_G[0].Period;
        uint32_t task_id    = SCH_tasks_G[0].TaskID;

        /* Xóa task khỏi đầu danh sách (Delay ở đầu lúc này bằng 0) */
        (void)SCH_Delete_Task(task_id);

        /* Nếu là task định kỳ (Period > 0), chèn lại vào danh sách với Delay = Period */
        if (period > 0U) {
            (void)SCH_Insert_Task_Internal(pFunc, period, period, task_id);
        }

        /* Thực thi hàm task */
        if (pFunc != NULL) {
            (*pFunc)();
        }
    }
}

uint8_t SCH_Get_Task_Count(void) {
    return SCH_count;
}
