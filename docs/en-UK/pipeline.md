# Pipeline
An implementation of operating system pipes.

## Table Of Contents
1. [Usage](#usage)
    1. [Construction](#construction)
    2. [Append](#append)
    3. [Access](#access)
    4. [Resize](#resize)
    5. [Reserve](#reserve)
    6. [Run](#run)
    7. [Delete](#delete)

## Usage
### Construction
To construct a new pipeline there are two functions defined: `pipeline_init` and `pipeline_init_with_capacity`. These functions are mainly self-explanatory. The difference between the two is that `pipeline_init` constructs a new pipeline with a pre-defined initial capacity, whereas `pipeline_init_with_capacity` constructs a new pipeline with a given capacity.
If either of these construction functions fails, the programme terminates with an `AllocationError`.

### Append
To append a command to the pipeline, the function `pipeline_append` is defined. This function takes in a command to append.
This function can fail with an `AllocationError` if the internal command array cannot be reallocated.

### Access
To access a command within the pipeline, two functions are defined: `pipeline_at` and `pipeline_items`.
The `pipeline_at` function takes in an index and returns a pointer to the command stored at that index. If the given index is outside the bounds of the pipeline, `NULL` is returned.

### Reserve
To reserve a given capacity for the pipeline, the `pipeline_reserve` function is defined. This function takes in a minimum capacity and ensures that the pipeline can accommodate at least that many commands.
This function can fail with an `AllocationError` if the internal command array cannot be reallocated, or an `OverflowError` if the requested allocation size exceeds the maximum representable value of `size_t`.

### Run
To execute the pipeline, the `pipeline_run` function is defined. This function takes in a pointer to a `pipeline_t` and executes each of its stored commands as a separate process.
Each command is connected to the next command through an operating system pipe. The standard output of one command becomes the standard input of the following command.
So, the following sequence of commands:
```shell
command_1
command_2
command_3
```
is executed as:
```shell
command_1 | command_2 | command_3
```
For example:
```c
pipeline_append(&pipeline, "grep \"hello world\"");
```
The command is interpreted as two arguments:
```shell
grep
hello world
```
Shell features such as variable substitution, wildcard expansion, redirection and command substitution are not supported.
The function waits for all successfully started processes to complete before returning.
The function returns `true` if all commands were started and completed successfully, otherwise `false`. An empty pipeline or a `NULL` pipeline also results in `false`.
If the internal process array cannot be allocated, the programme terminates with an `AllocationError`.

### Delete
To deallocate the pipeline, the `pipeline_delete` function is defined. This function deallocates both the pipeline's internal command array and all of the allocated command strings stored within it.