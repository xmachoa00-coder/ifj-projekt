/*
 * Project: IFJ26 compiler
 * File: cleanup.h
 * Description: Central cleanup of all modules before the compiler exits
 * Authors: Adéla Machová (xmachoa00)
 */

#ifndef CLEANUP_H
#define CLEANUP_H

/**
 * @brief Frees resources of all modules.
 *
 * Safe to call at any time (even before the modules were initialized)
 * and safe to call more than once. Must never report errors.
 */
void cleanup_all(void);

#endif // CLEANUP_H