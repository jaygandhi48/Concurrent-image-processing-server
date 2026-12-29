#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <netdb.h>
#include <unistd.h>
#define DECIMAL 10
#define EXIT_12 12
#define EXIT_1 1
#define EXIT_2 2
#define EXIT_5 5
#define MAGIC_NUM_5 5
#define MAGIC_NUM_6 6
#define EXIT_3 3
#define EXIT_19 19
#define EXIT_13 13
#define MAGIC_NUM_4 4
#define PREFIX 0x23107231

typedef struct Arguments {
    int portNum;
    char* detectFileName;
    char* outputFileName;
    char* replaceFileName;
    int detectCount;
    int outputCount;
    int replaceCount;
} Arguments;

typedef struct ResponseServer {
    uint32_t prefix;
    uint8_t optype;
    uint32_t dataSize;
    uint8_t* data;
} ResponseServer;

/**
 * Initializes the members of the Arguments struct to default values.
 *
 * @param finalArgs Pointer to an Arguments struct that will be initialized.
 *
 * This function sets integer fields to zero and pointer fields to NULL,
 * preparing the Arguments struct for further use.
 *
 * REF: docstring written by chat-gpt
 */
void initalise_arguments(Arguments* finalArgs)
{
    finalArgs->portNum = 0;
    finalArgs->detectFileName = NULL;
    finalArgs->outputFileName = NULL;
    finalArgs->replaceFileName = NULL;
    finalArgs->detectCount = 0;
    finalArgs->outputCount = 0;
    finalArgs->replaceCount = 0;
}

/**
 * Converts a string to an integer, with validation.
 *
 * @param intString Pointer to a string containing the integer representation.
 * @return The integer value if conversion succeeds, otherwise -1 if invalid
 * characters are found.
 *
 * This function uses strtol for conversion and verifies that the entire string
 * consists of valid numeric characters.
 *
 * REF: docstring written by chat-gpt. strtol was learnt through use of AI.
 */
int check_convert_to_int(char* intString)
{
    char* endPtr = NULL;
    int intRep = (int)strtol(intString, &endPtr, DECIMAL);
    if (*endPtr == '\0') {
        return intRep;
    }
    return -1;
}

/**
 * Displays a usage error message to stderr and exits the program with a
 * specific exit code. This function is called when invalid command line
 * arguments are detected.
 *
 * REF: docstring written by chat-gpt
 */
void usage_error_notification()
{
    fprintf(stderr,
            "Usage: ./uqfaceclient portnum [--detect filename] [--outputimage "
            "filename] "
            "[--replaceimage filename]\n");
    exit(EXIT_3);
}

/**
 * Processes command line arguments and stores them into the finalArgs struct.
 *
 * @param commandCount Pointer to the current index in argv.
 * @param argc         Number of command line arguments.
 * @param finalArgs    Pointer to an Arguments struct to store the results.
 * @param argv         Array of command line arguments.
 *
 * If an invalid argument is detected or an expected value is missing,
 * usage_error_notification() will be called.
 *
 * REF: docstring written by chat-gpt
 */
void process_argument_storage_logic(
        int* commandCount, int argc, Arguments* finalArgs, char* argv[])
{
    if (*commandCount == 1 && argv[*commandCount][0] != '\0') {
        finalArgs->portNum = atoi(argv[*commandCount]);
        (*commandCount)++;
        return;
    }
    if (*commandCount == 1 && argv[*commandCount][0] == '\0') {
        usage_error_notification();
    }

    if (*commandCount < argc && finalArgs->detectCount < 1
            && strcmp("--detect", argv[*commandCount]) == 0) {
        if ((*commandCount) + 1 < argc) {
            finalArgs->detectCount++;
            finalArgs->detectFileName = strdup(argv[(*commandCount) + 1]);
            (*commandCount) += 2;
        } else {
            usage_error_notification();
        }
    } else if (*commandCount < argc && finalArgs->outputCount < 1
            && strcmp("--outputimage", argv[*commandCount]) == 0) {
        if ((*commandCount) + 1 < argc) {
            finalArgs->outputCount++;
            finalArgs->outputFileName = strdup(argv[(*commandCount) + 1]);
            (*commandCount) += 2;
        } else {
            usage_error_notification();
        }
    } else if (*commandCount < argc && finalArgs->replaceCount < 1
            && strcmp("--replaceimage", argv[*commandCount]) == 0) {
        if ((*commandCount) + 1 < argc) {
            finalArgs->replaceCount++;
            finalArgs->replaceFileName = strdup(argv[(*commandCount) + 1]);
            (*commandCount) += 2;
        } else {
            usage_error_notification();
        }
    } else {
        usage_error_notification();
    }
}

/**
 * Validates that the files specified in the Arguments struct can be opened.
 *
 * @param finalArgs Pointer to an Arguments struct containing filenames to be
 * checked.
 *
 * This function attempts to open each file in the Arguments struct
 * (detectFileName, replaceFileName, outputFileName) with the appropriate mode.
 * If any file cannot be opened, an error message is printed to stderr and the
 * program exits with a specific exit code.
 *
 * REF: docstring written by chat-gpt
 */
void check_file_opening(Arguments* finalArgs)
{
    if (finalArgs == NULL) {
        fprintf(stderr, "uqfaceclient: finalArgs is NULL\n");
        exit(EXIT_5);
    }
    FILE* filePtrDetect = NULL;
    FILE* filePtrReplace = NULL;
    FILE* filePtrOutput = NULL;
    if (finalArgs->detectFileName != NULL) {
        filePtrDetect = fopen(finalArgs->detectFileName, "rb");
        if (!filePtrDetect) {
            fprintf(stderr,
                    "uqfaceclient: unable to open the input file \"%s\" for "
                    "reading\n",
                    finalArgs->detectFileName);
            exit(EXIT_12);
        }
        fclose(filePtrDetect);
    }
    if (finalArgs->replaceFileName != NULL) {
        filePtrReplace = fopen(finalArgs->replaceFileName, "rb");
        if (!filePtrReplace) {
            fprintf(stderr,
                    "uqfaceclient: unable to open the input file \"%s\" for "
                    "reading\n",
                    finalArgs->replaceFileName);
            exit(EXIT_12);
        }
        fclose(filePtrReplace);
    }
    if (finalArgs->outputFileName != NULL) {
        filePtrOutput = fopen(finalArgs->outputFileName, "wb");
        if (!filePtrOutput) {
            fprintf(stderr,
                    "uqfaceclient: unable to open the output file \"%s\" for "
                    "writing\n",
                    finalArgs->outputFileName);
            exit(MAGIC_NUM_5);
        }
        fclose(filePtrOutput);
    }
}

/**
 * Validates and processes command-line arguments.
 *
 * @param argc The count of command-line arguments.
 * @param argv Array of command-line argument strings.
 * @param finalArgs Pointer to an Arguments struct to store parsed data.
 *
 * This function ensures that the command-line arguments are valid and stores
 * the parsed information in the provided Arguments struct. It also ensures that
 * any required files exist and can be opened.
 *
 * REF: docstring written by chat-gpt
 */
void validate_commandline_args(int argc, char* argv[], Arguments* finalArgs)
{
    if (argc == 1) {
        usage_error_notification();
    }
    int commandCount = 1; // Start at one (skip program name)
    while (commandCount < argc) {
        process_argument_storage_logic(&commandCount, argc, finalArgs, argv);
    }
    check_file_opening(finalArgs);
}

/**
 * Reads the contents of a binary file into memory.
 *
 * @param finalArgs Pointer to an Arguments struct containing filenames.
 * @param fileType String indicating the type of file to read
 *                  ("detectFileName" or "replaceFileName").
 * @param fileSize Pointer to a uint32_t to store the size of the read file.
 *
 * This function opens the specified binary file, reads its entire contents into
 * dynamically allocated memory, and updates the fileSize with the file's size.
 * If there are any errors during file opening, reading, or memory allocation,
 * an error message is printed and NULL is returned.
 *
 * @return Pointer to the allocated memory buffer containing the file data,
 *         or NULL if an error occurred.
 *
 * REF: docstring written by chat-gpt. The use fseek() was learnt through the
 * use of AI.
 */
uint8_t* read_binary_file_memory(
        Arguments* finalArgs, char* fileType, uint32_t* fileSize)
{
    FILE* file = NULL;
    uint8_t* buffer = NULL;
    long filesize;
    if (strcmp(fileType, "detectFileName") == 0) {
        file = fopen(finalArgs->detectFileName, "rb");
    } else if (strcmp(fileType, "replaceFileName") == 0) {
        file = fopen(finalArgs->replaceFileName, "rb");
    } else {
        fprintf(stderr, "Invalid file type specified\n");
        return NULL;
    }
    if (!file) {
        fprintf(stderr, "Failed to open file\n");
        return NULL;
    }
    fseek(file, 0, SEEK_END);
    filesize = ftell(file);
    fseek(file, 0, SEEK_SET);
    buffer = (uint8_t*)malloc(filesize);
    if (!buffer) {
        fprintf(stderr, "Memory allocation failed\n");
        fclose(file);
        return NULL;
    }
    if (fread(buffer, 1, (size_t)filesize, file) != (size_t)filesize) {
        fprintf(stderr, "Error reading file\n");
        free(buffer);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *fileSize = (uint32_t)filesize;
    return buffer;
}

/**
 * Creates a buffer following a custom communication protocol.
 *
 * @param imageData Pointer to the primary image data.
 * @param imageSize Size of the primary image data in bytes.
 * @param replaceImageData Pointer to replacement image data (optional).
 * @param replaceImageSize Size of the replacement image data in bytes.
 * @param finalArgs Pointer to the Arguments struct, used to determine if
 * replacement image data is needed.
 * @param bufferSize Pointer to a uint32_t where the final buffer size will be
 * stored.
 *
 * This function creates a communication buffer that includes a fixed prefix, an
 * operation code, the size of the main image data, and the image data itself.
 * If a replacement image is specified, it includes additional size and data
 * fields for that image.
 *
 * @return Pointer to the allocated buffer containing the serialized data.
 *         The caller is responsible for freeing the buffer.
 *
 * REF: docstring written by chat-gpt
 */
uint8_t* create_communication_protocol_buffer(uint8_t* imageData,
        uint32_t imageSize, uint8_t* replaceImageData,
        uint32_t replaceImageSize, Arguments* finalArgs, uint32_t* bufferSize)
{
    uint32_t prefix = PREFIX;
    uint8_t op = 0; // 0 by default
    *bufferSize = MAGIC_NUM_4 + 1 + MAGIC_NUM_4 + imageSize;
    if (finalArgs->replaceFileName) {
        op = 1;
        *bufferSize = MAGIC_NUM_4 + 1 + MAGIC_NUM_4 + imageSize + MAGIC_NUM_4
                + replaceImageSize;
    }

    uint8_t* buffer = (uint8_t*)malloc(*bufferSize);
    if (!buffer) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(EXIT_1);
    }
    uint32_t offset = 0;
    memcpy(buffer + offset, &prefix, MAGIC_NUM_4);
    offset += MAGIC_NUM_4;
    buffer[offset] = op;
    offset++;
    memcpy(buffer + offset, &imageSize, sizeof(imageSize));
    offset += sizeof(imageSize);
    memcpy(buffer + offset, imageData, imageSize);
    offset += imageSize;

    if (finalArgs->replaceFileName) {
        memcpy(buffer + offset, &replaceImageSize, sizeof(replaceImageSize));
        offset += sizeof(replaceImageSize);
        memcpy(buffer + offset, replaceImageData,
                replaceImageSize); // Changed to replaceImageSize
    }
    return buffer;
}

/**
 * Reads the full content of a file descriptor into a buffer.
 *
 * @param fd File descriptor to read from.
 * @param buffer Pointer to the memory buffer where the data will be stored.
 * @param count Total number of bytes to read.
 *
 * This function ensures that the exact number of bytes specified by `count`
 * is read from the file descriptor. It reads in a loop until all bytes
 * have been read or an error occurs.
 *
 * @return 1 on success, -1 if an error occurs (including EOF).
 *
 * REF: docstring written by chat-gpt
 */
int read_full(int fd, void* buffer, size_t count)
{
    size_t totalBytes = 0;
    while (totalBytes < count) {
        ssize_t readBytes
                = read(fd, (char*)buffer + totalBytes, count - totalBytes);
        if (readBytes <= 0) {
            return -1;
        }
        totalBytes += readBytes;
    }
    return 1;
}

/**
 * Reads a server response from a file descriptor and fills the ResponseServer
 * struct.
 *
 * @param fileDescriptor File descriptor to read the response from.
 * @param res Pointer to a ResponseServer struct that will be filled with the
 * response data.
 *
 * This function reads:
 *  - 4-byte prefix (checks for a known value, exits on mismatch)
 *  - 1-byte operation type
 *  - 4-byte data size
 *  - Response data block
 *
 * It uses `read_full` to ensure all expected bytes are read. Memory is
 * allocated for the response data field in `res->data`, which the caller is
 * responsible for freeing.
 *
 * Exits with code 13 if there is any communication or memory allocation error.
 *
 * REF: docstring written by chat-gpt
 */
void read_server_response_data(int fileDescriptor, ResponseServer* res)
{
    uint32_t prefixStorage;
    uint8_t opByte;
    uint32_t dataSize;

    // Use read_full instead of read to ensure we get all the data
    if (read_full(fileDescriptor, &prefixStorage, MAGIC_NUM_4) != 1) {
        fprintf(stderr, "uqfaceclient: unexpected communication error\n");
        exit(EXIT_13);
    }

    uint32_t prefix = prefixStorage;
    if (prefix == PREFIX) {
        res->prefix = PREFIX;
    } else {
        fprintf(stderr, "uqfaceclient: unexpected communication error\n");
        exit(EXIT_13);
    }

    if (read_full(fileDescriptor, &opByte, 1) != 1) {
        fprintf(stderr, "uqfaceclient: unexpected communication error\n");
        exit(EXIT_13);
    }
    res->optype = opByte;

    if (read_full(fileDescriptor, &dataSize, MAGIC_NUM_4) != 1) {
        fprintf(stderr, "uqfaceclient: unexpected communication error\n");
        exit(EXIT_13);
    }
    res->dataSize = dataSize;

    res->data = malloc(res->dataSize);
    if (!res->data) {
        fprintf(stderr, "uqfaceclient: unexpected communication error\n");
        exit(EXIT_13);
    }

    if (read_full(fileDescriptor, res->data, res->dataSize) != 1) {
        free(res->data);
        fprintf(stderr, "uqfaceclient: unexpected communication error\n");
        exit(EXIT_13);
    }
}

/**
 * Handles the server response by writing the data to a file or to stdout.
 *
 * @param res Pointer to a ResponseServer struct containing the response data.
 * @param args Pointer to an Arguments struct containing the output file name if
 * specified.
 *
 * If the response type (`res->optype`) is 2, it writes the data to the
 * specified output file (if provided), or to stdout if not. If the response
 * type is not 2, it writes the response data as an error message to stderr and
 * exits.
 *
 * Memory in `res->data` is freed after writing.
 *
 * Exits with code 1, 2, or 5 on error.
 *
 * REF: docstring written by chat-gpt
 */
void handle_server_response(ResponseServer* res, Arguments* args)
{
    if (res->optype == 2) {
        if (args->outputFileName) {
            FILE* outputFile = fopen(args->outputFileName, "wb");
            if (!outputFile) {
                fprintf(stderr,
                        "uqfaceclient: unable to open output file for "
                        "writing\n");
                free(res->data);
                exit(EXIT_5);
            }

            if (fwrite(res->data, 1, res->dataSize, outputFile)
                    != res->dataSize) {
                fprintf(stderr, "uqfaceclient: error writing to output file\n");
                fclose(outputFile);
                free(res->data);
                exit(EXIT_1);
            }
            fclose(outputFile);
        } else {
            if (fwrite(res->data, 1, res->dataSize, stdout) != res->dataSize) {
                fprintf(stderr, "uqfaceclient: error writing to stdout\n");
                free(res->data);
                exit(EXIT_1);
            }
        }
    } else {
        fprintf(stderr,
                "uqfaceclient: received the following error message: \"");
        fwrite(res->data, 1, res->dataSize, stderr);
        fprintf(stderr, "\"\n");
        free(res->data);
        exit(EXIT_2);
    }
}

/**
 * Reads the server response and handles it accordingly.
 *
 * @param fileDescriptor File descriptor of the connected socket.
 * @param res Pointer to a ResponseServer struct that will hold the response.
 * @param args Pointer to an Arguments struct for output file configuration.
 *
 * This function reads the server response data using
 * `read_server_response_data` and then processes it using
 * `handle_server_response`.
 *
 * REF: docstring written by chat-gpt
 */
void read_server_response(
        int fileDescriptor, ResponseServer* res, Arguments* args)
{
    read_server_response_data(fileDescriptor, res);
    handle_server_response(res, args);
}

/**
 * Sets up a socket connection to the server using the given port.
 *
 * @param port The port number (as a string) to connect to.
 * @return On success, returns the file descriptor of the connected socket.
 *         On failure, returns -1 (getaddrinfo failure) or -2 (socket creation
 * failure). Exits with code 19 if connection to the server fails.
 *
 * This function:
 *  - Resolves "localhost" and the specified port using getaddrinfo.
 *  - Creates a TCP socket.
 *  - Connects to the server.
 *  - Frees resources like the addrinfo struct.
 *
 * The returned file descriptor can be used for communication with the server.
 *
 * REF: docstring written by chat-gpt
 */
int setup_socket_connection(const char* port)
{
    struct addrinfo* ai = 0;
    struct addrinfo hints;
    memset(&hints, 0, sizeof(struct addrinfo));
    hints.ai_family = AF_INET; // IPv4, for generic could use AF_UNSPEC
    hints.ai_socktype = SOCK_STREAM;

    int err;
    if ((err = getaddrinfo("localhost", port, &hints, &ai))) {
        fprintf(stderr, "getaddrinfo error: %s\n", gai_strerror(err));
        return -1; // could not work out the address
    }

    int fd = socket(AF_INET, SOCK_STREAM, 0); // 0 == use default protocol
    if (fd < 0) {
        perror("Socket creation failed");
        freeaddrinfo(ai);
        return -2;
    }

    if (connect(fd, ai->ai_addr, sizeof(struct sockaddr))) {
        fprintf(stderr,
                "uqfaceclient: cannot connect to the server on port \"%s\"\n",
                port);
        freeaddrinfo(ai);
        close(fd);
        exit(EXIT_19);
    }

    freeaddrinfo(ai);
    return fd;
}

/**
 * Processes the specified detect and replace files and sends them to the
 * server.
 *
 * @param fd File descriptor of the connected socket.
 * @param finalArgs Pointer to the Arguments struct containing file names and
 * options.
 * @return 0 on success, or an error code:
 *         4 - unable to read detect file,
 *         5 - unable to read replace file,
 *         6 - communication error (buffer creation or send failure).
 *
 * This function:
 *  - Reads the detect and replace files into memory (if provided).
 *  - Creates a communication buffer to send to the server.
 *  - Sends the buffer to the server.
 *  - Receives and handles the server response.
 *  - Cleans up allocated resources and closes the socket.
 *
 * REF: docstring written by chat-gpt
 */
int process_and_send_files(int fd, Arguments* finalArgs)
{
    uint32_t detectFileSize = 0;
    uint32_t replaceFileSize = 0;
    uint8_t* detectFileData = NULL;
    uint8_t* replaceFileData = NULL;
    ResponseServer res;
    if (finalArgs->detectFileName) {
        detectFileData = read_binary_file_memory(
                finalArgs, "detectFileName", &detectFileSize);
        if (!detectFileData) {
            close(fd);
            return MAGIC_NUM_4;
        }
    }
    if (finalArgs->replaceFileName) {
        replaceFileData = read_binary_file_memory(
                finalArgs, "replaceFileName", &replaceFileSize);
        if (!replaceFileData) {
            free(detectFileData);
            close(fd);
            return MAGIC_NUM_5;
        }
    }
    uint32_t commBufferSize = 0;
    uint8_t* commBuffer = create_communication_protocol_buffer(detectFileData,
            detectFileSize, replaceFileData, replaceFileSize, finalArgs,
            &commBufferSize);
    if (!commBuffer) {
        free(detectFileData);
        free(replaceFileData);
        close(fd);
        return MAGIC_NUM_6;
    }
    ssize_t sent = send(fd, commBuffer, commBufferSize, 0);
    if (sent != commBufferSize) {
        free(detectFileData);
        free(replaceFileData);
        free(commBuffer);
        close(fd);
        return MAGIC_NUM_6;
    }
    read_server_response(fd, &res, finalArgs);
    free(detectFileData);
    free(replaceFileData);
    free(commBuffer);
    free(res.data);
    close(fd);
    return 0;
}

/**
 * Sets up a socket connection and sends files to the server.
 *
 * @param finalArgs Pointer to the parsed command-line arguments.
 * @param argv Command-line argument array.
 * @return 0 on success, 1 if address resolution fails, 2 if socket creation
 * fails, or an error code returned by process_and_send_files().
 *
 * This function:
 *  - Extracts the port number from argv.
 *  - Calls setup_socket_connection() to create and connect the socket.
 *  - If the socket setup fails, returns an error code.
 *  - If the socket setup succeeds, calls process_and_send_files() to send data.
 */
int setup_socket(Arguments* finalArgs, char* argv[])
{
    const char* port = argv[1];

    int fd = setup_socket_connection(port);
    if (fd < 0) {
        return (fd == -1) ? 1 : 2;
    }

    return process_and_send_files(fd, finalArgs);
}

/**
 * Main function for the client program.
 *
 * @param argc Number of command-line arguments.
 * @param argv Array of command-line arguments.
 * @return Always returns 0.
 *
 * This function:
 *  - Initializes the Arguments structure.
 *  - Parses and validates the command-line arguments.
 *  - Calls setup_socket() to establish connection and send files.
 *  - Frees allocated memory for filenames in Arguments.
 */
int main(int argc, char* argv[])
{
    Arguments finalArgs;
    initalise_arguments(&finalArgs);
    validate_commandline_args(argc, argv, &finalArgs);
    setup_socket(&finalArgs, argv);
    free(finalArgs.detectFileName);
    free(finalArgs.outputFileName);
    free(finalArgs.replaceFileName);
    return 0;
}
