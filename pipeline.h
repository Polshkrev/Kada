
#ifndef PIPELINE_H_
#define PIPELINE_H_

#if defined(__cplusplus)
extern "C" {
#endif

#include <stdbool.h>    // bool
#include <stddef.h>     // size_t

// #define PROCESSES_IMPLEMENTATION
#include "processes.h" // process_array_t, process_array_init_with_capacity, process_array_append, process_array_wait, process_array_delete

/**
 * @brief Representation of a pipe between two processes.
 */
typedef struct
{
    process_t read;
    process_t write;
} pipe_t;

/**
 * @brief Representation a pipeline of commands.
 */
typedef struct
{
    size_t size;
    size_t capacity;
    char **commands;
} pipeline_t;

/**
 * @brief Construct a new pipeline.
 * @returns A new pipeline.
 * @exception If the pipeline can not be allocated on the heap, an `AllocationError` is printed to standard error and the programme exits.
 */
pipeline_t pipeline_init(void);

/**
 * @brief Construct a new pipeline of a given capacity.
 * @param capacity Initial capacity of the pipeline.
 * @returns A new pipeline with a given capacity.
 * @exception If the pipeline can not be allocated on the heap, an `AllocationError` is printed to standard error and the programme exits.
 */
pipeline_t pipeline_init_with_capacity(size_t capacity);

/**
 * @brief Add a command to the pipeline.
 * @param pipeline Pipeline to modify.
 * @param command Command string to copy.
 */
void pipeline_append(pipeline_t *pipeline, const char *command);

/**
 * @brief Access the pipeline at a given index.
 * @param pipeline Pipeline to access.
 * @param index Index at which to access the pipeline.
 * @returns A view to the command stored within the pipeline at a given index.
 * @returns If the index is greater than or equal to the size of the pipeline, `NULL` is returned
 */
const char *pipeline_at(const pipeline_t *pipe, size_t index);

/**
 * @brief Obtain a non-null terminated representation of the pipeline.
 * @param pipeline Pipeline to represent.
 * @returns A non-null terminated representation of the pipeline.
 */
char **pipeline_items(const pipeline_t *pipeline);

/**
 * @brief Resize the pipeline by a factor of `two`.
 * @param pipeline Pipeline to resize.
 * @exception If the pipeline can not be reallocated, an `AllocationError` is printed to standard error and the programme exits.
 */
void pipeline_resize(pipeline_t *pipeline);

/**
 * @brief Resize the pipeline by a given scalar value.
 * @param pipeline Pipeline to resize.
 * @param scalar Scalar value by which to resize the pipeline.
 * @exception If the pipeline can not be reallocated, an `AllocationError` is printed to standard error and the programme exits.
 */
void pipeline_resize_by(pipeline_t *pipeline, size_t scalar);

/**
 * @brief Ensure that a given pipeline has a given capacity.
 * @param pipeline Pipeline to reserve.
 * @param capacity Minimum capacity required.
 * @exception If the requested capacity overflows, an `OverflowError` is printed to standard error and the programme exits.
 * @exception If the pipeline can not be reallocated, an `AllocationError` is printed to standard error and the programme exits.
 */
void pipeline_reserve(pipeline_t *pipeline, size_t capacity);

/**
 * @brief Run the given pipeline.
 * @param pipeline Pipeline to run.
 * @return True if all commands started and completed successfully, else false.
 * @exception If the process array can not be allocated, an `AllocationError` is printed to standard error and the programme exits.
 */
bool pipeline_run(pipeline_t *pipeline);

/**
 * @brief Deallocate a pipeline.
 * @param pipeline Pipeline to deallocate.
 */
void pipeline_delete(pipeline_t *pipeline);

#if defined(__cplusplus)
}
#endif

#endif // PIPELINE_H_

#ifdef PIPELINE_IMPLEMENTATION

#include <stdio.h>  // fprintf, stderr
#include <stdlib.h> // malloc, realloc, free, exit, EXIT_FAILURE
#include <string.h> // strlen, strcpy, memset
#include <stdint.h> // SIZE_MAX

#ifdef _WIN32
    #include <minwindef.h> // BOOL, TRUE
    #include <processenv.h> // GetStdHandle
    #include <namedpipeapi.h> // CreatePipe
    #include <handleapi.h> // CloseHandle
    #include <processthreadsapi.h> // CreateProcess, STARTUPINFO, PROCESS_INFORMATION
    #include <winbase.h> // ZeroMemory, SECURITY_ATTRIBUTES, STARTF_USESTDHANDLES, STD_OUTPUT_HANDLE, STD_INPUT_HANDLE, STD_ERROR_HANDLE
#else
    #include <unistd.h> // pipe, fork, dup2, close, execvp, _exit
    #include <sys/types.h> // pid_t
#endif

#define PIPELINE_INITIAL_CAPACITY 64
#define PIPELINE_COMMAND_CAPACITY 256
#ifndef _WIN32
    #define PIPELINE_ARGUMENT_CAPACITY 64
#endif // _WIN32

/**
 * @brief Construct a new pipeline.
 * @returns A new pipeline.
 * @exception If the pipeline can not be allocated on the heap, an `AllocationError` is printed to standard error and the programme exits.
 */
pipeline_t pipeline_init(void)
{
    return pipeline_init_with_capacity(PIPELINE_INITIAL_CAPACITY);
}

/**
 * @brief Construct a new pipeline of a given capacity.
 * @param capacity Initial capacity of the pipeline.
 * @returns A new pipeline with a given capacity.
 * @exception If the pipeline can not be allocated on the heap, an `AllocationError` is printed to standard error and the programme exits.
 */
pipeline_t pipeline_init_with_capacity(size_t capacity)
{
    size_t clamped_capacity = capacity == 0 ? 1 : capacity;
    char **commands = (char **)malloc(clamped_capacity * sizeof(char *));
    if (commands == NULL)
    {
        fprintf(stderr, "AllocationError: Can not allocate enough memeory for command array.\n");
        exit(1);
    }
    return (pipeline_t)
    {
        .size = 0,
        .capacity = clamped_capacity,
        .commands = commands
    };
}

/**
 * @brief Append a given command to the pipeline.
 * @param pipeline Pipeline to which to append.
 * @param command Command to append to the pipeline.
 * @exception If the pipeline can not be reallocated, an `AllocationError` is printed to standard error and the programme exits.
 */
void pipeline_append(pipeline_t *pipeline, const char *command)
{
    if (pipeline == NULL || command == NULL || command[0] == '\0') return;
    else if (pipeline->size >= pipeline->capacity)
    {
        pipeline_resize(pipeline);
    }
    pipeline->commands[pipeline->size++] = strdup(command);
}

/**
 * @brief Access the pipeline at a given index.
 * @param pipeline Pipeline to access.
 * @param index Index at which to access the pipeline.
 * @returns A view to the command stored within the pipeline at a given index.
 * @returns If the index is greater than or equal to the size of the pipeline, `NULL` is returned
 */
const char *pipeline_at(const pipeline_t *pipeline, size_t index)
{
    if (index >= pipeline->size) return NULL;
    return pipeline->commands[index];
}

/**
 * @brief Obtain a non-null terminated representation of the pipeline.
 * @param pipeline Pipeline to represent.
 * @returns A non-null terminated representation of the pipeline.
 */
char **pipeline_items(const pipeline_t *pipeline)
{
    return pipeline->commands;
}

/**
 * @brief Resize the pipeline by a factor of `two`.
 * @param pipeline Pipeline to resize.
 * @exception If the pipeline can not be reallocated, an `AllocationError` is printed to standard error and the programme exits.
 */
void pipeline_resize(pipeline_t *pipeline)
{
    pipeline_resize_by(pipeline, 2);
}

/**
 * @brief Resize the pipeline by a given scalar value.
 * @param pipeline Pipeline to resize.
 * @param scalar Scalar value by which to resize the pipeline.
 * @exception If the pipeline can not be reallocated, an `AllocationError` is printed to standard error and the programme exits.
 */
void pipeline_resize_by(pipeline_t *pipeline, size_t scalar)
{
    if (pipeline == NULL || scalar < 2) return;
    else if (pipeline->capacity > (SIZE_MAX / scalar))
    {
        fprintf(stderr, "OverflowError: The capacity has overflown its type.\n");
        pipeline_delete(pipeline);
        exit(1);
    }
    pipeline->capacity *= scalar;
    char **commands = (char **)realloc(pipeline->commands, pipeline->capacity * sizeof(char *));
    if (commands == NULL)
    {
        fprintf(stderr, "AllocationError: Can not reallocate the command array.\n");
        pipeline_delete(pipeline);
        exit(1);
    }
    pipeline->commands = commands;
}

/**
 * @brief Ensure that a given pipeline has a given capacity.
 * @param pipeline Pipeline to reserve.
 * @param capacity Minimum capacity required.
 * @exception If the requested capacity overflows, an `OverflowError` is printed to standard error and the programme exits.
 * @exception If the pipeline can not be reallocated, an `AllocationError` is printed to standard error and the programme exits.
 */
void pipeline_reserve(pipeline_t *pipeline, size_t capacity)
{
    if (capacity <= pipeline->capacity) return;
    else if (capacity > SIZE_MAX / sizeof(*pipeline->commands))
    {
        fprintf(stderr, "OverflowError: The capacity of the pipeline has overflowed its type.\n");
        pipeline_delete(pipeline);
        exit(EXIT_FAILURE);
    }
    char **items = (char **)realloc(pipeline->commands, capacity * sizeof(*pipeline->commands));
    if (NULL == items)
    {
        fprintf(stderr, "AllocationError: Can not reserve %zu bytes for the pipeline.\n", capacity);
        pipeline_delete(pipeline);
        exit(EXIT_FAILURE);
    }
    pipeline->commands = items;
    pipeline->capacity = capacity;
}

/**
 * @brief Deallocate a pipeline.
 * @param pipeline Pipeline to deallocate.
 */
void pipeline_delete(pipeline_t *pipeline)
{
    if (NULL == pipeline || pipeline->commands == NULL) return;
    for (size_t i = 0; i < pipeline->size; ++i)
    {
        free(pipeline->commands[i]);
    }
    free(pipeline->commands);
    pipeline->size = 0;
    pipeline->capacity = 0;
    pipeline->commands = NULL;
}

#ifndef _WIN32
/**
 * @brief Split a command into arguments respecting double quotes.
 * @param command Mutable command buffer.
 * @param arguments Output argument array.
 * @param capacity Number of entries in the argument array.
 * @return Number of arguments, or `SIZE_MAX` on failure.
 * @note This function modifies the supplied command buffer. It does not perform shell expansion, redirection, or variable substitution.
 */
static size_t __pipeline_split_arguments(char *command, char **arguments, size_t capacity)
{
    if (command == NULL || arguments == NULL || capacity < 2) return SIZE_MAX;
    char *read_cursor = command;
    char *write_cursor = command;
    size_t count = 0;
    bool quoted = false;
    while (*read_cursor != '\0')
    {
        while (*read_cursor == ' ' || *read_cursor == '\t') read_cursor++;

        if (*read_cursor == '\0') break;
        else if (count + 1 >= capacity) return SIZE_MAX;
        arguments[count++] = write_cursor;
        while (*read_cursor != '\0')
        {
            if (*read_cursor == '"')
            {
                quoted = !quoted;
                read_cursor++;
                continue;
            }
            if (!quoted && (*read_cursor == ' ' || *read_cursor == '\t'))
            {
                read_cursor++;
                break;
            }
            *write_cursor++ = *read_cursor++;
        }

        if (quoted) return SIZE_MAX;
        *write_cursor++ = '\0';
    }
    arguments[count] = NULL;
    return count;
}
#endif // _WIN32

#ifdef _WIN32
/**
 * @brief Set whether a pipe handle can be inherited by child processes.
 * @param handle Handle to modify.
 * @param inherit Whether the handle should be inheritable.
 * @return True if the handle was modified successfully, else false.
 */
static bool __pipeline_pipe_set_inheritance(process_t handle, bool inherit)
{
    if (handle == INVALID_PROCESS) return false;
    DWORD flags = inherit ? HANDLE_FLAG_INHERIT : 0;
    return SetHandleInformation(handle, HANDLE_FLAG_INHERIT, flags) != 0;
}
#endif

/**
 * @brief Start a command with the specified given input and output.
 * @param command Non-null-terminated string representation of a command to start.
 * @param output Handle to the output of the process. If the given handle is invalid, the standard output handle of the process will be used.
 * @param input Handle to the input of the process. If the given handle is invalid, the standard input handle of the process will be used.
 * @param process Result of the started process.
 * @return True if the process was started successfully, else false.
 */
static bool __pipeline_process_start(char *command, process_t output, process_t input, process_t *process)
{
    if (command == NULL || process == NULL) return false;
    *process = INVALID_PROCESS;
#ifdef _WIN32
    STARTUPINFOA startup_info;
    ZeroMemory(&startup_info, sizeof(STARTUPINFOA));

    PROCESS_INFORMATION process_info;
    ZeroMemory(&process_info, sizeof(PROCESS_INFORMATION));

    startup_info.cb = sizeof(startup_info);
    startup_info.dwFlags = STARTF_USESTDHANDLES;
    startup_info.hStdOutput = process_invalid(output) ? GetStdHandle(STD_OUTPUT_HANDLE) : output;
    startup_info.hStdInput = process_invalid(input) ? GetStdHandle(STD_INPUT_HANDLE) : input;
    startup_info.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    BOOL success = CreateProcessA(NULL, command, NULL, NULL, TRUE, 0, NULL, NULL, &startup_info, &process_info);
    if (!success) return false;
    CloseHandle(process_info.hThread);
    *process = process_info.hProcess;
#else
    char command_copy[PIPELINE_COMMAND_CAPACITY] = {0};
    char *arguments[PIPELINE_ARGUMENT_CAPACITY] = {0};
    size_t command_length = strlen(command);
    if (command_length == 0 || command_length >= sizeof(command_copy)) return false;
    strcpy(command_copy, command);
    size_t argument_capacity = sizeof(arguments) / sizeof(arguments[0]);
    size_t argument_count = __pipeline_split_arguments(command_copy, arguments, argument_capacity);
    if (argument_count == SIZE_MAX) return false;
    pid_t process_id = fork();
    if (process_id < 0) return false;
    else if (process_id == 0)
    {
        if (input != INVALID_PROCESS && dup2(input, STDIN_FILENO) < 0) _exit(EXIT_FAILURE);
        else if (output != INVALID_PROCESS)
        {
            if (dup2(output, STDOUT_FILENO) < 0)  _exit(EXIT_FAILURE);
            else if (dup2(output, STDERR_FILENO) < 0) _exit(EXIT_FAILURE);
        }
        else if (input != INVALID_PROCESS && input != STDIN_FILENO) close(input);
        if (output != INVALID_PROCESS && output != STDOUT_FILENO) close(output);
        execvp(arguments[0], arguments);
        _exit(EXIT_FAILURE);
    }
    *process = process_id;
#endif // _WIN32
    return true;
}

/**
 * @brief Initialise a given pipe.
 * @param value Pointer to the pipe structure to initialise.
 * @returns True if the given pipe was initialised successfully, else false.
 */
static bool __pipeline_pipe_init(pipe_t *value)
{
    if (value == NULL) return false;
    value->read = INVALID_PROCESS;
    value->write = INVALID_PROCESS;
#ifdef _WIN32
    SECURITY_ATTRIBUTES attributes;
    ZeroMemory(&attributes, sizeof(SECURITY_ATTRIBUTES));
    attributes.nLength = sizeof(attributes);
    attributes.bInheritHandle = TRUE;
    if (!CreatePipe(&value->read, &value->write, &attributes, 0)) return false;
#else
    int descriptors[2];
    if (pipe(descriptors) != 0) return false;
    value->read = descriptors[0];
    value->write = descriptors[1];
#endif // _WIN32
    return true;
}

/**
 * @brief Close a given pipe handle.
 * @param handle Process handle to close.
 * @return True if the given process handle was closed successfully, else false.
 */
static bool __pipeline_pipe_close_handle(process_t *handle)
{
    if (handle == NULL || *handle == INVALID_PROCESS) return true;
#ifdef _WIN32
    bool success = CloseHandle(*handle) != 0;
#else
    bool success = close(*handle) == 0;
#endif // _WIN32
    *handle = INVALID_PROCESS;
    return success;
}

/**
 * @brief Close both ends of a given pipe.
 * @param value Pipe to close.
 * @return True if both handles were closed successfully, else false.
 */
static bool __pipeline_pipe_close(pipe_t *value)
{
    if (value == NULL) return false;
    bool read_success = __pipeline_pipe_close_handle(&value->read);
    bool write_success = __pipeline_pipe_close_handle(&value->write);
    return read_success && write_success;
}

/**
 * @brief Run the given pipeline.
 * @param pipeline Pipeline to run.
 * @return True if all commands started and completed successfully, else false.
 * @exception If the process array can not be allocated, an `AllocationError` is printed to standard error and the programme exits.
 */
bool pipeline_run(pipeline_t *pipeline)
{
    if (pipeline == NULL || pipeline->size == 0) return false;

    process_array_t processes = process_array_init_with_capacity(pipeline->size);
    bool success = true;
    process_t input = INVALID_PROCESS;
    for (size_t index = 0; index < pipeline->size; ++index)
    {
        pipe_t next_pipe =
        {
            .read = INVALID_PROCESS,
            .write = INVALID_PROCESS
        };
        bool has_next = index + 1 < pipeline->size;
        if (has_next)
        {
            if (!__pipeline_pipe_init(&next_pipe))
            {
                success = false;
                break;
            }
#ifdef _WIN32
            if (!__pipeline_pipe_set_inheritance(next_pipe.read, false))
            {
                __pipeline_pipe_close(&next_pipe);
                success = false;
                break;
            }
#endif // _WIN32
        }
        process_t process = INVALID_PROCESS;
        if (!__pipeline_process_start(pipeline->commands[index], has_next ? next_pipe.write : INVALID_PROCESS, input, &process))
        {
            __pipeline_pipe_close_handle(&input);
            __pipeline_pipe_close(&next_pipe);
            success = false;
            break;
        }
        __pipeline_pipe_close_handle(&input);
        if (has_next)
        {
            __pipeline_pipe_close_handle(&next_pipe.write);
#ifdef _WIN32
            if (!__pipeline_pipe_set_inheritance(next_pipe.read, true))
            {
                __pipeline_pipe_close_handle(&next_pipe.read);
                process_array_append(&processes, process);
                success = false;
                break;
            }
#endif // _WIN32
        }
        process_array_append(&processes, process);
        input = has_next ? next_pipe.read : INVALID_PROCESS;
    }
    __pipeline_pipe_close_handle(&input);
    if (!process_array_wait(&processes)) success = false;
    process_array_delete(&processes);
    return success;
}

#endif // PIPELINE_IMPLEMENTATION