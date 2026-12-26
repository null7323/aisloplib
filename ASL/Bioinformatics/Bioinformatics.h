#pragma once

// ============================================================================
//  ASL/Bioinformatics/Bioinformatics.h
//  生物信息门类汇总头
//
//  内容
//  --------------------------------------------------------------------------
//    * Sequence.h     —— FASTA / FASTQ 解析、DNA 合法性、反向互补、转录、
//                        标准遗传密码表翻译、GC 含量
//    * GeneticCode.h  —— transl_table 1 密码子查询、氨基酸代号互转、
//                        翻译/转录/反向互补、GC 含量、残基分子量
//    * Alignment.h    —— Needleman-Wunsch 全局比对、Smith-Waterman 局部比对、
//                        Levenshtein 编辑距离、比对一致率
// ============================================================================

#include "Alignment.h"
#include "GeneticCode.h"
#include "Sequence.h"
#include "Phylogenetics.h"
#include "GenomePerfKernels.h"
