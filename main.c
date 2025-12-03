#include "include/Logger.h"
#include "include/LogConfig.h"
#include "include/LogEnum.h"
#include "include/LogCache.h"
#include <stdio.h>
#include <windows.h>
#include <stdlib.h>
#include "include/Debug.h"

int main() {
    Debug_init(0, NULL);
    // 1. 获取配置单例并检查

    LogConfig* cfg = LogConfig_get_instance();
    if (cfg == NULL) {
        printf("错误：LogConfig 单例初始化失败！\n");
        return -1;
    }

    // 2. 获取缓存单例并检查
    LogCache* cache = LogCache_get_instance();
    if (cache == NULL) {
        printf("错误：LogCache 单例初始化失败！\n");
        cfg->method->destroy(cfg);
        return -1;
    }

    // 测试文件输出
    printf("=== 测试文件输出 ===\n");
    cfg->method->set_log_type(cfg, File);
    cfg->method->set_file_path(cfg, "app")->method->set_log_level(cfg, Fatal);
    cfg->method->set_format(cfg, "%time [%level] %message (%file:%line)");
    cfg->method->set_max_size(cfg, 1024 * 1024); // 1MB
    cfg->method->set_flush_interval_ms(cfg, 3000); // 3秒自动刷盘
    cfg->method->set_flush_count_threshold(cfg, 5); // 5条触发刷盘

    // 初始化文件写入器（关键：首次设置类型后更新）


    // 输出日志（验证 __FILE__/__LINE__ 正确记录）
    LOG_DEBUG("这是一条 DEBUG 日志%d", 123);
    LOG_INFO("这是一条 INFO 日志");
    LOG_WARN("这是一条 WARN 日志");
    LOG_ERROR("这是一条 ERROR 日志");
    LOG_FATAL("这是一条 FATAL 日志（会立即刷盘）");

    // 测试缓存阈值（超过5条会自动刷盘）
    for (int i = 0; i < 10; i++) {
        char msg[64];
        snprintf(msg, sizeof(msg), "循环日志 %d", i);
        LOG_INFO(msg);
    }

    printf("等待3秒，测试定时刷盘...\n");
    Sleep(3000);
    cache->method->Flush(cache); // 手动刷盘
    printf("手动刷盘完成\n");

    // 测试控制台输出（切换类型后更新写入器）
    printf("\n=== 测试控制台输出 ===\n");
    cfg->method->set_log_type(cfg, Console);



    // 关键：更新为控制台写入器

    // 输出控制台日志（验证格式化和位置记录）
    LOG_INFO("这是控制台输出的 INFO 日志");
    LOG_ERROR("这是控制台输出的 ERROR 日志%d", 123);

    // 清理资源（先停止消费线程，再销毁）
    cache->method->stop_consumer(cache);
    cache->method->destroy(cache);
    cfg->method->destroy(cfg);

    printf("\n测试完成！日志已保存到 app_日期.log 文件中\n");
    Debug_destroy();
    return 0;
}