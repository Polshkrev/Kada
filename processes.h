#ifndef PROCESSES_H_
#define PROCESSES_H_

#if defined(__cplusplus)
extern "C" {
#endif

#include <stddef.h> // size_t

#define PROCESS_IMPLEMENTATION
#include "process.h" // process_t, process_wait

#include "lib/c/attributes.h" // NODISCARD

/**
 * @brief Representation of a process array.
 */
typedef struct
{
    size_t size;
    size_t capacity;
    process_t *processes;
} process_array_t;

/**
 * @brief Construct a new process array of a fixed capacity.
 * @returns A new process array of a fixed capacity.
 * @exception If the process array can not be allocated on the heap, an `AllocationError` is printed to standard error and the programme exits.
 */
NODISCARD process_array_t process_array_init(void);

/**
 * @brief Construct a new process array of a given capacity.
 * @param capacity Capacity with which to construct a new process array.
 * @returns A new process array of a given capacity.
 * @exception If the process array can not be allocated on the heap, an `AllocationError` is printed to standard error and the programme exits.
 */
NODISCARD process_array_t process_array_init_with_capacity(size_t capacity);

/**
 * @brief Append a given process to a process array.
 * @param processes Process array to which to append.
 * @param process Process to append to the array.
 * @exception If the process array can not be reallocated, an `AllocationError` is printed to standard error and the programme exits.
 */
void process_array_append(process_array_t *processes, process_t process);

/**
 * @brief Access a process array at a given index.
 * @param processes Process array to access.
 * @param index Index at which to access the process array.
 * @returns A pointer to a process within the given process array at the given index.
 * @exception If the index is greater than or equal to the size of the process array, an `OutOfRangeError` is printed to standard error and the programme exits.
 */
NODISCARD process_t *process_array_at(process_array_t *processes, size_t index);

/**
 * @brief Wait for an array of processes.
 * @param processes Processes on which to wait.
 * @returns True if each of the processes within the array can be successfully waited on, else false.
 */
bool process_array_wait(process_array_t *processes);

/**
 * @brief Resize a given process array by a factor of two.
 * @param processes Process array to resize.
 * @exception If the process array can not be reallocated, an `AllocationError` is printed to standard error and the programme exits.
 */
void process_array_resize(process_array_t *processes);

/**
 * @brief Resize a given process array by a given scaler value.
 * @param processes Process array to resize.
 * @param scaler Scaler value by which to resize the process array.
 * @exception If the process array can not be reallocated, an `AllocationError` is printed to standard error and the programme exits.
 */
void process_array_resize_by(process_array_t *processes, size_t scaler);

/**
 * @brief Deallocate the process array.
 * @param processes Process array to delete.
 */
void process_array_delete(process_array_t *processes);

#if defined(__cplusplus)
}
#endif

#endif // PROCESSES_H_

#ifdef PROCESSES_IMPLEMENTATION

#if defined(__cplusplus)
extern "C" {
#endif

#include <stdlib.h> // malloc, realloc free, exit, NULL
#include <stdio.h> // fprintf, stderr

/**
 * @brief Initial fixed capacity of a process array.
 */
#define PROCESS_ARRAY_INITIAL_CAPACITY 256

/**
 * @brief Construct a new process array of a fixed capacity.
 * @returns A new process array of a fixed capacity.
 * @exception If the process array can not be allocated on the heap, an `AllocationError` is printed to standard error and the programme exits.
 */
NODISCARD process_array_t process_array_init(void)
{
    return process_array_init_with_capacity(PROCESS_ARRAY_INITIAL_CAPACITY);
}

/**
 * @brief Construct a new process array of a given capacity.
 * @param capacity Capacity with which to construct a new process array.
 * @returns A new process array of a given capacity.
 * @exception If the process array can not be allocated on the heap, an `AllocationError` is printed to standard error and the programme exits.
 */
NODISCARD process_array_t process_array_init_with_capacity(size_t capacity)
{
    size_t clamped_capacity = capacity == 0 ? 1 : capacity;
    process_t *processes = (process_t *)malloc(sizeof(process_t) * clamped_capacity);
    if (NULL == processes)
    {
        fprintf(stderr, "AllocationError: Can not allocate enough memory for a new process array.\n");
        exit(1);
    }
    return (process_array_t)
    {
        .size = 0,
        .capacity = clamped_capacity,
        .processes = processes
    };
}

/**
 * @brief Append a given process to a process array.
 * @param processes Process array to which to append.
 * @param process Process to append to the process array.
 * @exception If the process array can not be reallocated, an `AllocationError` is printed to standard error and the programme exits.
 */
void process_array_append(process_array_t *processes, process_t process)
{
    if (processes->size >= processes->capacity)
    {
        process_array_resize(processes);
    }
    processes->processes[processes->size++] = process;
}

/**
 * @brief Access a process array at a given index.
 * @param processes Process array to access.
 * @param index Index at which to access the process array.
 * @returns A pointer to a process within the given process array at the given index.
 * @exception If the index is greater than or equal to the size of the process array, an `OutOfRangeError` is printed to standard error and the programme exits.
 */
NODISCARD process_t *process_array_at(process_array_t *processes, size_t index)
{
    if (index >= processes->size) return NULL;
    return &processes->processes[index];
}

/**
 * @brief Wait for an array of processes.
 * @param processes Processes on which to wait.
 * @returns True if each of the processes within the array can be successfully waited on, else false.
 */
bool process_array_wait(process_array_t *processes)
{
    bool success = true;
    for (size_t i = 0; i < processes->size; ++i)
    {
        success = process_wait(processes->processes[i]) && success;
    }
    return success;
}

/**
 * @brief Resize a given process array by a factor of two.
 * @param processes Process array to resize.
 * @exception If the process array can not be reallocated, an `AllocationError` is printed to standard error and the programme exits.
 */
void process_array_resize(process_array_t *processes)
{
    process_array_resize_by(processes, 2);
}

/**
 * @brief Safely divide a given dividend size by a given divisor size.
 * @param dividend Dividend to which to divide.
 * @param divisor Divisor from which to divide.
 * @returns The quotient of the given sizes.
 * @exception If the given divisor is zero, a `ZeroDivisionError` is printed to `stderr` and the programme exits.
 */
NODISCARD static size_t __safe_processes_size_divide(size_t dividend, size_t divisor)
{
    if (divisor == 0)
    {
        fprintf(stderr, "ZeroDivisionError: Can not divide by zero.\n");
        exit(1);
    }
    return (dividend / divisor);
}

/**
 * @brief Resize a given process array by a given scaler value.
 * @param processes Process array to resize.
 * @param scaler Scaler value by which to resize the process array.
 * @exception If the process array can not be reallocated, an `AllocationError` is printed to standard error and the programme exits.
 */
void process_array_resize_by(process_array_t *processes, size_t scaler)
{
    if (scaler < 2) return;
    else if (processes->capacity > (SIZE_MAX / scaler))
    {
        fprintf(stderr, "OverflowError: The capacity has overflown its type.\n");
        process_array_delete(processes);
        exit(1);
    }
    size_t capacity = processes->capacity * scaler;
    if (capacity > __safe_processes_size_divide(SIZE_MAX, sizeof(char)))
    {
        fprintf(stderr, "OverflowError: The processes allocation size has overflown its type.\n");
        process_array_delete(processes);
        exit(1);
    }
    void *items = realloc(processes->processes, capacity * sizeof(process_t));
    if (NULL == processes->processes)
    {
        fprintf(stderr, "AllocationError: Can not reallocate the process array.\n");
        process_array_delete(processes);
        exit(1);
    }
    processes->capacity = capacity;
    processes->processes = (process_t *)items;
}

/**
 * @brief Deallocate the process array.
 * @param processes Process array to delete.
 */
void process_array_delete(process_array_t *processes)
{
    if (!processes->processes) return;
    for (size_t i = 0; i < processes->size; ++i)
    {
        if (!process_close(processes->processes[i])) return;
    }
    free(processes->processes);
    processes->processes = NULL;
    processes->capacity = 0;
    processes->size = 0;
}

#if defined(__cplusplus)
}
#endif

#endif // PROCESSES_IMPLEMENTATION