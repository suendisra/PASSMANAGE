/**
  @file     pm-int.h
  @brief    Header file for PASSMAN application internals
*/
#ifndef _PM_INT_H_
#define _PM_INT_H_

void DefaultsGenerate(void);
void DefaultsModerate(void);

void DestroyGenerate(void);

BOOL SetupGenerate(const QUAD dims);
BOOL SetupModerate(const QUAD dims);

#endif
