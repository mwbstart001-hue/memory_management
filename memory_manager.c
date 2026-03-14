#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 分区结构体
typedef struct Block {
  int id;             // 作业 ID (0 表示空闲)
  int start_addr;     // 起始地址
  int size;           // 分区大小
  int is_free;        // 是否空闲 (1: 是, 0: 否)
  int algo;           // 分配算法 (0: 空闲/无, 1: FF, 2: BF, 3: WF)
  struct Block *next; // 后继指针
  struct Block *prev; // 前驱指针
} Block;

Block *head = NULL;     // 内存块链表头
int total_memory = 640; // 总内存大小 (KB)
int batch_mode = 0;     // 批处理模式标志

// 获取算法名称
const char* get_algo_name(int algo_id) {
  switch (algo_id) {
    case 1: return "FF";
    case 2: return "BF";
    case 3: return "WF";
    default: return "--";
  }
}

// 初始化内存为一个大的空闲块
void init_memory(int size) {
  head = (Block *)malloc(sizeof(Block));
  head->id = 0;
  head->start_addr = 0;
  head->size = size;
  head->is_free = 1;
  head->algo = 0;
  head->next = NULL;
  head->prev = NULL;
}

// 打印当前内存状态
void display_status() {
  printf("\n当前主存状态表:\n");
  printf("-------------------------------------------------------------\n");
  printf("| 起始地址 |  大小(KB) |   状态   |   作业ID   | 分配算法 |\n");
  printf("-------------------------------------------------------------\n");
  Block *p = head;
  while (p != NULL) {
    printf("| %8d | %8d | %8s | %10d | %8s |\n", p->start_addr, p->size,
           p->is_free ? "空闲" : "占用", p->is_free ? 0 : p->id,
           get_algo_name(p->algo));
    p = p->next;
  }
  printf("-------------------------------------------------------------\n");
}

// 分配逻辑：在指定块之后分割出新块
void split_block(Block *target, int job_id, int request_size, int algo) {
  if (target->size > request_size) {
    // 分割出新的空闲块
    Block *new_free_block = (Block *)malloc(sizeof(Block));
    new_free_block->id = 0;
    new_free_block->start_addr = target->start_addr + request_size;
    new_free_block->size = target->size - request_size;
    new_free_block->is_free = 1;
    new_free_block->algo = 0;

    // 插入链表
    new_free_block->next = target->next;
    new_free_block->prev = target;
    if (target->next != NULL) {
      target->next->prev = new_free_block;
    }
    target->next = new_free_block;
  }

  // 更新原块为占用块
  target->id = job_id;
  target->size = request_size;
  target->is_free = 0;
  target->algo = algo;
}

// 查找指定 ID 的块是否已存在
Block *find_block_by_id(int job_id) {
  if (job_id == 0)
    return NULL;
  Block *p = head;
  while (p != NULL) {
    if (!p->is_free && p->id == job_id)
      return p;
    p = p->next;
  }
  return NULL;
}

// 1. 最先适应法 (FF)
int allocate_ff(int job_id, int size) {
  if (size <= 0)
    return 0;
  if (find_block_by_id(job_id) != NULL)
    return -1; // -1 表示 ID 已存在
  Block *p = head;
  while (p != NULL) {
    if (p->is_free && p->size >= size) {
      split_block(p, job_id, size, 1);
      return 1;
    }
    p = p->next;
  }
  return 0;
}

// 2. 最佳适应法 (BF)
int allocate_bf(int job_id, int size) {
  if (size <= 0)
    return 0;
  if (find_block_by_id(job_id) != NULL)
    return -1;
  Block *best = NULL;
  Block *p = head;
  while (p != NULL) {
    if (p->is_free && p->size >= size) {
      if (best == NULL || p->size < best->size) {
        best = p;
      }
    }
    p = p->next;
  }

  if (best != NULL) {
    split_block(best, job_id, size, 2);
    return 1;
  }
  return 0;
}

// 3. 最坏适应法 (WF)
int allocate_wf(int job_id, int size) {
  if (size <= 0)
    return 0;
  if (find_block_by_id(job_id) != NULL)
    return -1;
  Block *worst = NULL;
  Block *p = head;
  while (p != NULL) {
    if (p->is_free && p->size >= size) {
      if (worst == NULL || p->size > worst->size) {
        worst = p;
      }
    }
    p = p->next;
  }

  if (worst != NULL) {
    split_block(worst, job_id, size, 3);
    return 1;
  }
  return 0;
}

// 回收逻辑并合并相邻空闲区
int free_memory(int job_id) {
  Block *p = head;
  int found = 0;
  while (p != NULL) {
    if (!p->is_free && p->id == job_id) {
      p->is_free = 1;
      p->id = 0;
      p->algo = 0;
      found = 1;

      // 尝试与后一个块合并
      if (p->next != NULL && p->next->is_free) {
        Block *temp = p->next;
        p->size += temp->size;
        p->next = temp->next;
        if (temp->next != NULL) {
          temp->next->prev = p;
        }
        free(temp);
      }

      // 尝试与前一个块合并
      if (p->prev != NULL && p->prev->is_free) {
        Block *temp = p->prev;
        temp->size += p->size;
        temp->next = p->next;
        if (p->next != NULL) {
          p->next->prev = temp;
        }
        free(p);
        p = temp; // 指针回退到合并后的块，以便后续逻辑一致 (虽然此处已结束)
      }
      break;
    }
    p = p->next;
  }
  return found;
}

int main(int argc, char *argv[]) {
  int choice, algo = 1; // 默认 FF
  int job_id, size;

  // 解析命令行参数
  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--batch") == 0) batch_mode = 1;
  }

  init_memory(total_memory);

  while (1) {
    if (!batch_mode) {
      printf("\n--- 动态分区主存分配模拟应用 ---\n");
      printf("当前算法: %s\n",
             algo == 1 ? "最先适应(FF)"
                       : (algo == 2 ? "最佳适应(BF)" : "最坏适应(WF)"));
      printf("1. 设置分配算法\n");
      printf("2. 分配主存\n");
      printf("3. 回收主存\n");
      printf("4. 显示主存状态\n");
      printf("0. 退出\n");
      printf("请选择操作: ");
    }
    if (scanf("%d", &choice) != 1)
      break;

    switch (choice) {
    case 1: {
      int new_algo;
      if (!batch_mode) printf("请选择算法 (1:FF, 2:BF, 3:WF): ");
      scanf("%d", &new_algo);
      if (new_algo >= 1 && new_algo <= 3) {
        algo = new_algo;
        printf("✔ 已切换为: %s\n",
               algo == 1 ? "最先适应(FF)"
                         : (algo == 2 ? "最佳适应(BF)" : "最坏适应(WF)"));
      } else {
        printf("无效选择，算法保持为: %s\n",
               algo == 1 ? "最先适应(FF)"
                         : (algo == 2 ? "最佳适应(BF)" : "最坏适应(WF)"));
      }
      break;
    }
    case 2:
      if (!batch_mode) printf("输入作业ID和所需大小(KB): ");
      scanf("%d %d", &job_id, &size);
      int res = 0;
      if (algo == 1)
        res = allocate_ff(job_id, size);
      else if (algo == 2)
        res = allocate_bf(job_id, size);
      else
        res = allocate_wf(job_id, size);

      if (res == 1)
        printf("分配成功！\n");
      else if (res == -1)
        printf("分配失败：作业ID %d 已存在。\n", job_id);
      else
        printf("分配失败：内存不足、无合适分区或输入大小非法。\n");
      display_status();
      break;
    case 3:
      if (!batch_mode) printf("输入要回收的作业ID: ");
      scanf("%d", &job_id);
      if (free_memory(job_id))
        printf("回收成功！\n");
      else
        printf("未找到该作业或回收失败。\n");
      display_status();
      break;
    case 4:
      display_status();
      break;
    case 0:
      printf("正在退出系统...\n");
      return 0;
    default:
      printf("无效选择，请重试。\n");
    }
  }
  return 0;
}
