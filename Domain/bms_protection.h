/**
 * @file bms_protection.h
 */
#ifndef BMS_PROTECTION_H
#define BMS_PROTECTION_H

#include "bms_model.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * 按快照评估应触发的故障位。
 * 返回值是当前周期检测到的故障位集合（未做锁存——锁存由 bms_fault 处理）。
 */
bms_fault_flags_t bms_protection_evaluate(const bms_snapshot_t *snap);

#ifdef __cplusplus
}
#endif

#endif /* BMS_PROTECTION_H */
