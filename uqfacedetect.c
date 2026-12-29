#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <ctype.h>
#include <string.h>
#include <pthread.h>
#include <opencv2/imgcodecs/imgcodecs_c.h>
#include <opencv2/imgproc/imgproc_c.h>
#include <opencv2/objdetect/objdetect_c.h>
#include <semaphore.h>
#include <signal.h>
#define DECIMAL 10
#define EXIT_FAILURE_19 19
#define EXIT_FAILURE_1 1
#define EXIT_FAILURE_3 3
#define EXIT_FAILURE_4 4
#define EXIT_FAILURE_20 20
#define UINT32_MAX_VALUE 4294967295U
#define UINT32_MAX_VALUEL 4294967295UL
#define MAGIC_NUM_4 4
#define MAGIC_NUM_3 3
#define MAGIC_NUM_6 6
#define MAGIC_NUM_10 10
#define MAGIC_NUM_10000 10000
#define ALL_BITS_ONE 0xFFFFFFFF
#define PREFIX 0x23107231
#define MAGIC_NUM_65535 65535

typedef struct Arguments {
    int portNum;
    int maxConn;
    uint32_t maxSize;
} Arguments;

typedef struct Stats {
    uint32_t connectedClients;
    uint32_t overallClients;
    uint32_t detectRequests;
    uint32_t replaceRequests;
    uint32_t invalidRequests;
    pthread_mutex_t statsMutex;
} Stats;

typedef struct ConnectionLimiter {
    sem_t connectionSemaphore;
    int maxConnections;
} ConnectionLimiter;

typedef struct ServerResponse {
    uint32_t prefix;
    uint8_t optype;
    uint32_t dataSize;
    uint8_t* data;
} ServerResponse;

typedef struct ThreadArgs {
    int fd;
    sem_t* protectFile;
    Stats* stats;
    uint32_t maxSize;
    sem_t* connectionSemaphore;
} ThreadArgs;

/**
 * Initializes the given Arguments structure by setting all its fields to zero.
 *
 * @param finalArgs Pointer to the Arguments structure to initialize.
 *
 * This function sets the portNum, maxConn, and maxSize fields of the
 * Arguments structure to zero to ensure a clean starting state.
 *
 * REF: docstring written by chatgpt
 */
void initalise_arguments(Arguments* finalArgs)
{
    finalArgs->portNum = 0;
    finalArgs->maxConn = 0;
    finalArgs->maxSize = 0;
}

/**
 * Converts a numeric string to an integer and verifies the conversion.
 *
 * @param intString The string to convert to an integer.
 * @return The converted integer if successful, -1 if the string is invalid.
 *
 * This function uses strtol to parse the string as an integer in decimal
 * format (as defined by the DECIMAL macro). If the entire string is valid
 * (no leftover characters), it returns the integer; otherwise, it returns -1.
 *
 * REF: docstring written by chatgpt. Use of strtol was leart through AI. (see
 * toolHistory.txt)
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
 * Converts a numeric string to a uint32_t value.
 *
 * @param intString The numeric string to convert.
 * @param result Pointer to store the converted uint32_t value.
 * @return 1 if the conversion was successful, 0 otherwise.
 *
 * This function uses strtoul() to convert the string to an unsigned long,
 * checks that the entire string was valid, and ensures the value does not
 * exceed the maximum value for a uint32_t (4294967295).
 *
 * REF: docstring written by chat-gpt. the use of strtoul was learnt through use
 * of AI
 */
int convert_string_to_uint32(char* intString, uint32_t* result)
{
    char* endPtr = NULL;
    unsigned long val = strtoul(intString, &endPtr, MAGIC_NUM_10);
    if (*endPtr != '\0' || val > UINT32_MAX_VALUEL) {
        return 0;
    }

    *result = (uint32_t)val;
    return 1;
}

/**
 * Validates and parses command-line arguments, storing results in finalArgs.
 *
 * @param argc Number of command-line arguments.
 * @param argv Array of command-line argument strings.
 * @param finalArgs Pointer to Arguments structure to store parsed values.
 *
 * This function checks that argc is 3 or 4, and verifies that:
 *  - maxconns (argv[1]) is a valid integer between 0 and 10000,
 *  - maxsize (argv[2]) is a valid uint32, allowing 0 to mean max uint32,
 *  - optional portnumber (argv[3]) if provided is a valid integer between 0 and
 * 65535. If any check fails, it prints usage information and exits with
 * EXIT_FAILURE_19. Valid values are stored in the finalArgs structure.
 *
 * REF: docstring written by chatgpt
 */
void check_validity_arguments(int argc, char* argv[], Arguments* finalArgs)
{
    if (argc < MAGIC_NUM_3 || argc > MAGIC_NUM_4) {
        fprintf(stderr,
                "Usage: ./uqfacedetect maxconns maxsize [portnumber]\n");
        exit(EXIT_FAILURE_19);
    }

    int maxConn = check_convert_to_int(argv[1]);
    if (maxConn < 0 || maxConn > MAGIC_NUM_10000) {
        fprintf(stderr,
                "Usage: ./uqfacedetect maxconns maxsize [portnumber]\n");
        exit(EXIT_FAILURE_19);
    }
    finalArgs->maxConn = maxConn;
    uint32_t maxSize;
    if (argv[2][0] == '\0') {
        fprintf(stderr,
                "Usage: ./uqfacedetect maxconns maxsize [portnumber]\n");
        exit(EXIT_FAILURE_19);
    }
    if (!convert_string_to_uint32(argv[2], &maxSize)) {
        fprintf(stderr,
                "Usage: ./uqfacedetect maxconns maxsize [portnumber]\n");
        exit(EXIT_FAILURE_19);
    }
    if (maxSize == 0) {
        finalArgs->maxSize = ALL_BITS_ONE;
    } else {
        finalArgs->maxSize = maxSize;
    }

    if (argc == MAGIC_NUM_4) {
        if (argv[MAGIC_NUM_3][0] == '\0') {
            fprintf(stderr,
                    "Usage: ./uqfacedetect maxconns maxsize [portnumber]\n");
            exit(EXIT_FAILURE_19);
        }
        int port = check_convert_to_int(argv[MAGIC_NUM_3]);
        if (argv[MAGIC_NUM_3][0] == '\0' || port < 0
                || port > MAGIC_NUM_65535) {
            fprintf(stderr,
                    "Usage: ./uqfacedetect maxconns maxsize [portnumber]\n");
            exit(EXIT_FAILURE_19);
        }
        finalArgs->portNum = port;
    }
}

/**
 * Converts all characters in the given buffer to uppercase.
 *
 * @param buffer Pointer to the character buffer to modify.
 * @param len Length of the buffer.
 * @return Pointer to the modified buffer (same as input).
 *
 * The function iterates through the buffer and replaces each character with its
 * uppercase equivalent using the standard library function toupper.
 *
 * REF: docstring written by chatgpt
 */
char* capitalise(char* buffer, int len)
{
    for (int i = 0; i < len; i++) {
        buffer[i] = (char)toupper((int)buffer[i]);
    }
    return buffer;
}

/**
 * Reads a binary file from a specified location into a memory buffer.
 *
 * @param fileSize Pointer to a uint32_t variable where the size of the file
 * will be stored.
 * @param place Determines which file to open:
 *              0 -> "/tmp/imagefile.jpg"
 *              non-zero -> "/local/courses/csse2310/resources/a4/responsefile"
 * @return Pointer to a dynamically allocated buffer containing the file
 * contents, or NULL on failure.
 *
 * The function opens the file, determines its size, allocates memory, reads the
 * entire file into memory, and returns the buffer. The caller is responsible
 * for freeing the allocated memory.
 *
 * REF: docstring written by chatgpt. Also parts of code suck as fseek()
 * was learned through AI (See toolHistory.txt)
 */
uint8_t* read_binary_file_memory(uint32_t* fileSize, int place)
{
    FILE* file = NULL;
    uint8_t* buffer = NULL;
    long filesize;
    if (place == 0) {
        file = fopen("/tmp/imagefile.jpg", "rb");
    } else {
        file = fopen("/local/courses/csse2310/resources/a4/responsefile", "rb");
    }
    if (!file) {
        fprintf(stderr, "Failed to open file\n");
        return NULL;
    }
    fseek(file, 0, SEEK_END);
    filesize = ftell(file);
    fseek(file, 0, SEEK_SET);
    buffer = (uint8_t*)malloc(filesize);
    // Read file into buffer
    if (fread(buffer, 1, filesize, file) != (size_t)filesize) {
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
 * Creates a listening socket bound to the specified port on all available IPv4
 * addresses.
 *
 * @param port A string representing the port number to bind the socket to.
 * @return The file descriptor of the created listening socket.
 *
 * The function performs the following steps:
 * - Initializes the addrinfo struct to specify IPv4 TCP socket and passive
 * flag.
 * - Calls getaddrinfo() to obtain address structures for binding.
 * - Creates a socket with socket().
 * - Sets the socket option SO_REUSEADDR to allow quick reuse of the port.
 * - Binds the socket to the specified port on all available interfaces.
 * - Starts listening on the socket with a backlog of 10 connections.
 * - Prints the actual port number the socket is bound to.
 * - Cleans up allocated resources and returns the listening socket file
 * descriptor.
 *
 * If any step fails, prints an error message and exits with a corresponding
 * exit code.
 *
 * REF: docstring written by chatgpt
 */
int open_listen(const char* port)
{
    struct addrinfo* ai = 0;
    struct addrinfo hints;
    memset(&hints, 0, sizeof(struct addrinfo));
    hints.ai_family = AF_INET; // IPv4
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE; // listen on all IP addresses
    int err;
    if ((err = getaddrinfo(NULL, port, &hints, &ai))) {
        fprintf(stderr, "%s\n", gai_strerror(err));
        exit(EXIT_FAILURE_1);
    }
    int listenfd = socket(AF_INET, SOCK_STREAM, 0);
    if (listenfd < 0) {
        perror("Error creating socket");
        freeaddrinfo(ai);
        exit(EXIT_FAILURE_1);
    }
    int optVal = 1;
    if (setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, &optVal, sizeof(int))
            < 0) {
        perror("Error setting socket option");
        freeaddrinfo(ai);
        close(listenfd);
        exit(EXIT_FAILURE_1);
    }
    if (bind(listenfd, ai->ai_addr, ai->ai_addrlen) < 0) {
        fprintf(stderr, "uqfacedetect: unable to listen on given port \"%s\"\n",
                port);
        freeaddrinfo(ai);
        close(listenfd);
        exit(EXIT_FAILURE_4);
    }
    if (listen(listenfd, MAGIC_NUM_10) < 0) {
        perror("Listen");
        freeaddrinfo(ai);
        close(listenfd);
        exit(EXIT_FAILURE_4);
    }
    struct sockaddr_in addr;
    socklen_t addrlen = sizeof(addr);
    if (getsockname(listenfd, (struct sockaddr*)&addr, &addrlen) == 0) {
        fprintf(stderr, "%d\n", ntohs(addr.sin_port));
    }
    freeaddrinfo(ai);
    return listenfd;
}

/**
 * Reads exactly 'count' bytes from the given file descriptor into the buffer.
 *
 * This function attempts to read repeatedly until either the requested number
 * of bytes is read or an error occurs. If a read returns 0 or less, it is
 * treated as an error.
 *
 * @param fd The file descriptor to read from.
 * @param buffer The buffer to read the data into.
 * @param count The number of bytes to read.
 * @return 1 if the requested bytes are successfully read; -1 if an error or EOF
 * occurs.
 *
 * REF: docstring written by chatgpt
 */
int read_full(int fd, void* buffer, size_t count)
{
    size_t totalBytes = 0;
    while (totalBytes < count) {
        ssize_t readBytes
                = read(fd, (uint8_t*)buffer + totalBytes, count - totalBytes);
        if (readBytes <= 0) {
            return -1;
        }
        totalBytes += readBytes;
    }
    return 1;
}

/**
 * Writes binary image data to a temporary file "/tmp/imagefile.jpg".
 *
 * The function opens the file in write mode, writes the provided data, and
 * closes the file. If the file cannot be opened or no bytes are written, it
 * reports an error and exits.
 *
 * @param detectData Pointer to the image data to write.
 * @param detectDataSize Size in bytes of the image data.
 *
 * REF: docstring written by chatgpt
 */
void write_to_temp_image(uint8_t* detectData, uint32_t detectDataSize)
{
    FILE* filePtr;
    filePtr = fopen("/tmp/imagefile.jpg", "w+");
    if (!filePtr) {
        fprintf(stderr,
                "uqfacedetect: unable to open the image file for writing");
        exit(EXIT_FAILURE_20);
    }
    int numberOfBytesWritten = fwrite(detectData, 1, detectDataSize, filePtr);
    if (numberOfBytesWritten == 0) {
        fprintf(stderr, "No image data");
    }
    fclose(filePtr);
}

/**
 * Reads the binary image file "/tmp/imagefile.jpg" into memory and sets
 * the corresponding fields of a ServerResponse struct.
 *
 * @param serverRes Pointer to the ServerResponse struct to update.
 *                  On success, its 'data' field points to the image buffer,
 *                  and 'dataSize' contains the size of the image data.
 *
 * REF: docstring written by chatgpt
 */
void set_final_image(ServerResponse* serverRes)
{
    uint8_t* imagebufferdata;
    uint32_t imagesize;
    imagebufferdata = read_binary_file_memory(&imagesize, 0);
    serverRes->dataSize = imagesize;
    serverRes->data = imagebufferdata;
}

/**
 * Replaces detected faces in the given frame with the replacement image.
 *
 * For each detected face in 'faces', the function resizes the 'replace' image
 * to the face's size, then overlays the replacement onto the frame. If the
 * replacement image has an alpha channel, pixels with zero alpha are skipped
 * (transparent).
 *
 * @param frame The source image where faces will be replaced.
 * @param replace The image used to replace detected faces.
 * @param faces Sequence of detected faces as rectangles.
 *
 * REF: docstring written by chatgpt. Function broken down using AI (See
 * toolHistory.txt)
 */
void perform_face_replacement(IplImage* frame, IplImage* replace, CvSeq* faces)
{
    const int bgraChannels = 4;
    const int alphaIndex = 3;

    for (int i = 0; i < faces->total; i++) {
        CvRect* face = (CvRect*)cvGetSeqElem(faces, i);
        IplImage* resized = cvCreateImage(cvSize(face->width, face->height),
                IPL_DEPTH_8U, replace->nChannels);
        cvResize(replace, resized, CV_INTER_AREA);

        char* frameData = frame->imageData;
        char* faceData = resized->imageData;

        for (int y = 0; y < face->height; y++) {
            for (int x = 0; x < face->width; x++) {
                int faceIndex
                        = (resized->widthStep * y) + (x * resized->nChannels);
                if ((resized->nChannels == bgraChannels)
                        && (faceData[faceIndex + alphaIndex] == 0)) {
                    continue;
                }
                int frameIndex = (frame->widthStep * (face->y + y))
                        + ((face->x + x) * frame->nChannels);
                frameData[frameIndex + 0] = faceData[faceIndex + 0];
                frameData[frameIndex + 1] = faceData[faceIndex + 1];
                frameData[frameIndex + 2] = faceData[faceIndex + 2];
            }
        }
        cvReleaseImage(&resized);
    }
}

/**
 * Performs face detection and replacement on a stored image file.
 *
 * Loads the input image, detects faces using Haar cascades, then replaces
 * detected faces with the provided replacement image data.
 * The replaced image is saved back to the same temporary file.
 *
 * @param replaceData Pointer to the replacement image data.
 * @param replaceDataSize Size in bytes of the replacement image data.
 * @return 0 on success; non-zero error codes on failure.
 *         2 if cascade file fails to load,
 *         3 if input image fails to load,
 *         4 if replacement image fails to load.
 *
 * REF: docstring written by chatgpt. Function brocken down using AI.
 */
int replace_image_logic(uint8_t* replaceData, uint32_t replaceDataSize)
{
    const float haarScaleFactor = 1.1;
    const int haarMinNeighbours = 4;
    const int haarFlags = 0;
    const int haarMinSize = 0;
    const int haarMaxSize = 1000;
    const char* const faceCascadeFilename
            = "/local/courses/csse2310/resources/a4/"
              "haarcascade_frontalface_alt2.xml";
    char* inputFilenameDetect = "/tmp/imagefile.jpg";
    char* outputFilename = "/tmp/imagefile.jpg";
    CvHaarClassifierCascade* faceCascade = (CvHaarClassifierCascade*)cvLoad(
            faceCascadeFilename, NULL, NULL, NULL);
    if (!faceCascade) {
        return 2;
    }
    IplImage* frame = cvLoadImage(inputFilenameDetect, CV_LOAD_IMAGE_COLOR);
    if (!frame) {
        cvReleaseHaarClassifierCascade(&faceCascade);
        return MAGIC_NUM_3;
    }
    write_to_temp_image(replaceData, replaceDataSize);
    char* inputFilenameReplace = "/tmp/imagefile.jpg";
    IplImage* replace
            = cvLoadImage(inputFilenameReplace, CV_LOAD_IMAGE_UNCHANGED);
    if (!replace) {
        cvReleaseImage(&frame);
        cvReleaseHaarClassifierCascade(&faceCascade);
        return MAGIC_NUM_4;
    }
    IplImage* frameGray = cvCreateImage(cvGetSize(frame), IPL_DEPTH_8U, 1);
    cvCvtColor(frame, frameGray, CV_BGR2GRAY);
    cvEqualizeHist(frameGray, frameGray);
    CvMemStorage* storage = cvCreateMemStorage(0);
    cvClearMemStorage(storage);
    CvSeq* faces = cvHaarDetectObjects(frameGray, faceCascade, storage,
            haarScaleFactor, haarMinNeighbours, haarFlags,
            cvSize(haarMinSize, haarMinSize), cvSize(haarMaxSize, haarMaxSize));
    perform_face_replacement(frame, replace, faces);
    cvSaveImage(outputFilename, frame, 0);
    cvReleaseImage(&frame);
    cvReleaseImage(&replace);
    cvReleaseImage(&frameGray);
    cvReleaseHaarClassifierCascade(&faceCascade);
    cvReleaseMemStorage(&storage);
    return 0;
}

/**
 * Processes detected faces in the given frame and detects eyes within each
 * face. Draws a magenta ellipse around each detected face and blue circles over
 * the detected eyes. Only draws eye circles if exactly two eyes are detected
 * within a face.
 *
 * @param frame         The input image (color) where detections will be drawn.
 * @param frameGray     The grayscale version of the input image, used for
 * detection.
 * @param faces         Sequence of detected faces (CvSeq of CvRect).
 * @param eyesCascade   Haar cascade classifier for eye detection.
 *
 * This function creates and manages temporary image ROIs and memory storage for
 * eye detection, which are released after processing each face.
 *
 * REF: docstring written by chat-gpt. Function brocken down using AI.
 */
void process_faces_and_eyes(IplImage* frame, IplImage* frameGray, CvSeq* faces,
        CvHaarClassifierCascade* eyesCascade)
{
    const float haarScaleFactor = 1.1;
    const int haarMinNeighbours = 4;
    const int haarFlags = 0;
    const int haarMinSize = 0;
    const int haarMaxSize = 1000;
    const int ellipseStartAngle = 0;
    const int ellipseEndAngle = 360;
    const int lineThickness = 4;
    const int lineType = 8;
    const int shift = 0;
    for (int i = 0; i < faces->total; i++) {
        CvRect* face = (CvRect*)cvGetSeqElem(faces, i);
        CvPoint center
                = {face->x + face->width / 2, face->y + face->height / 2};
        const CvScalar magenta = cvScalar(255, 0, 255, 0);
        const CvScalar blue = cvScalar(255, 0, 0, 0);
        cvEllipse(frame, center, cvSize(face->width / 2, face->height / 2), 0,
                ellipseStartAngle, ellipseEndAngle, magenta, lineThickness,
                lineType, shift);
        IplImage* faceROI
                = cvCreateImage(cvGetSize(frameGray), IPL_DEPTH_8U, 1);
        cvCopy(frameGray, faceROI, NULL);
        cvSetImageROI(faceROI, *face);
        CvMemStorage* eyeStorage = cvCreateMemStorage(0);
        cvClearMemStorage(eyeStorage);
        CvSeq* eyes = cvHaarDetectObjects(faceROI, eyesCascade, eyeStorage,
                haarScaleFactor, haarMinNeighbours, haarFlags,
                cvSize(haarMinSize, haarMinSize),
                cvSize(haarMaxSize, haarMaxSize));
        if (eyes->total == 2) { // Only if exactly 2 eyes detected
            for (int j = 0; j < eyes->total; j++) {
                CvRect* eye = (CvRect*)cvGetSeqElem(eyes, j);
                CvPoint eyeCenter = {face->x + eye->x + eye->width / 2,
                        face->y + eye->y + eye->height / 2};
                int radius = cvRound((eye->width / 2 + eye->height / 2) / 2);
                cvCircle(frame, eyeCenter, radius, blue, lineThickness,
                        lineType, shift);
            }
        }
        cvReleaseImage(&faceROI);
        cvReleaseMemStorage(&eyeStorage);
    }
}

/**
 * Loads an image from a predefined file, converts it to grayscale, equalizes
 * the histogram, and detects faces using a Haar cascade classifier.
 *
 * @param frame         Pointer to the IplImage* to hold the loaded color image.
 * @param frameGray     Pointer to the IplImage* to hold the grayscale image.
 * @param storage       Pointer to CvMemStorage* used for object detection.
 * @param faceCascade   Haar cascade classifier for face detection.
 * @param serverRes     Pointer to a ServerResponse struct used for error
 * messaging.
 * @param success       Pointer to an integer flag set to 1 on success, 0 on
 * failure.
 *
 * @return CvSeq*       Sequence of detected faces or NULL if image loading
 * fails.
 *
 * The function manages memory allocation and sets the success flag and server
 * response appropriately if the input image is invalid.
 *
 * REF: docstring written by chat-gpt. Function brocken down using AI
 */
CvSeq* setup_and_detect_faces(IplImage** frame, IplImage** frameGray,
        CvMemStorage** storage, CvHaarClassifierCascade* faceCascade,
        ServerResponse* serverRes, int* success)
{
    const float haarScaleFactor = 1.1;
    const int haarMinNeighbours = 4;
    const int haarFlags = 0;
    const int haarMinSize = 0;
    const int haarMaxSize = 1000;
    char* inputFilename = "/tmp/imagefile.jpg";
    *frame = cvLoadImage(inputFilename, CV_LOAD_IMAGE_COLOR);
    if (!*frame) {
        *success = 0;
        serverRes->dataSize = strlen("invalid image");
        serverRes->data = (uint8_t*)"invalid image";
        return NULL;
    }
    *frameGray = cvCreateImage(cvGetSize(*frame), IPL_DEPTH_8U, 1);
    cvCvtColor(*frame, *frameGray, CV_BGR2GRAY);
    cvEqualizeHist(*frameGray, *frameGray);
    *storage = cvCreateMemStorage(0);
    cvClearMemStorage(*storage);

    return cvHaarDetectObjects(*frameGray, faceCascade, *storage,
            haarScaleFactor, haarMinNeighbours, haarFlags,
            cvSize(haarMinSize, haarMinSize), cvSize(haarMaxSize, haarMaxSize));
}

/**
 * Loads Haar cascades for face and eye detection, then loads an image,
 * detects faces, and processes each detected face and its eyes.
 * Saves the resulting image with drawn detections to a temporary file.
 * Updates the server response and success flag depending on detection results.
 *
 * @param serverRes Pointer to ServerResponse struct for storing response data.
 * @param success   Pointer to an int flag, set to 1 on success, 0 otherwise.
 *
 * The function performs resource allocation and ensures proper cleanup
 * of allocated images, cascades, and memory storage.
 *
 * REF: docstring written by chat-gpt. Function brocken down using AI
 */
void detect_faces(ServerResponse* serverRes, int* success)
{
    const char* const faceCascadeFilename
            = "/local/courses/csse2310/resources/a4/"
              "haarcascade_frontalface_alt2.xml";
    const char* const eyesCascadeFilename
            = "/local/courses/csse2310/resources/a4/"
              "haarcascade_eye_tree_eyeglasses.xml";
    char* outputFilename = "/tmp/imagefile.jpg";
    CvHaarClassifierCascade* faceCascade = (CvHaarClassifierCascade*)cvLoad(
            faceCascadeFilename, NULL, NULL, NULL);
    CvHaarClassifierCascade* eyesCascade = (CvHaarClassifierCascade*)cvLoad(
            eyesCascadeFilename, NULL, NULL, NULL);
    if (!faceCascade || !eyesCascade) {
        return;
    }
    IplImage* frame = NULL;
    IplImage* frameGray = NULL;
    CvMemStorage* storage = NULL;
    CvSeq* faces = setup_and_detect_faces(
            &frame, &frameGray, &storage, faceCascade, serverRes, success);
    if (!faces) {
        // Image loading failed, cleanup cascades and return
        cvReleaseHaarClassifierCascade(&faceCascade);
        cvReleaseHaarClassifierCascade(&eyesCascade);
        return;
    }
    if (faces->total == 0) {
        *success = 0;
        serverRes->dataSize = strlen("no faces detected in image");
        serverRes->data = (uint8_t*)"no faces detected in image";
        cvReleaseImage(&frame);
        cvReleaseImage(&frameGray);
        cvReleaseHaarClassifierCascade(&faceCascade);
        cvReleaseHaarClassifierCascade(&eyesCascade);
        cvReleaseMemStorage(&storage);
        return;
    }
    process_faces_and_eyes(frame, frameGray, faces, eyesCascade);
    cvSaveImage(outputFilename, frame, 0);
    *success = 1;
    cvReleaseImage(&frame);
    cvReleaseImage(&frameGray);
    cvReleaseHaarClassifierCascade(&faceCascade);
    cvReleaseHaarClassifierCascade(&eyesCascade);
    cvReleaseMemStorage(&storage);
}

/**
 * Sends the prepared server response data over a socket file descriptor.
 * The data packet includes a prefix, operation type, data size, and the data
 * payload. Allocates a buffer for the packet, copies all parts sequentially,
 * sends it, and then frees the buffer. Exits on memory allocation failure.
 *
 * @param fd         The socket file descriptor to send data through.
 * @param serverRes  Pointer to the ServerResponse struct containing data to
 * send.
 *
 * On failure to send data, an error message is printed using perror.
 *
 * REF: docstring written by chat-gpt
 */
void send_client_data(int fd, ServerResponse* serverRes)
{
    uint32_t bufferSize = MAGIC_NUM_4 + 1 + serverRes->dataSize + MAGIC_NUM_4;
    uint8_t* buffer = (uint8_t*)malloc(bufferSize);
    if (!buffer) {
        exit(EXIT_FAILURE_1);
    }
    uint32_t offset = 0;
    memcpy(buffer + offset, &(serverRes->prefix), MAGIC_NUM_4);
    offset += MAGIC_NUM_4;
    buffer[offset] = serverRes->optype;
    offset += 1;
    memcpy(buffer + offset, &(serverRes->dataSize),
            sizeof(serverRes->dataSize));
    offset += sizeof(serverRes->dataSize);

    memcpy(buffer + offset, serverRes->data, serverRes->dataSize);
    offset += serverRes->dataSize;
    ssize_t sent = send(fd, buffer, bufferSize, 0);
    if (sent == 0) {
        perror("Send failed");
    }
    free(buffer);
}

/**
 * Sends a predefined error image over the given socket file descriptor.
 * The image is read into memory using read_binary_file_memory, then sent,
 * and finally the allocated memory is freed.
 *
 * @param fd  The socket file descriptor to send the error image through.
 *
 * REF: docstring written by chat-gpt
 */
static void send_error_image(int fd)
{
    uint8_t* imagebufferdata;
    uint32_t imagesize;
    imagebufferdata = read_binary_file_memory(&imagesize, 1);
    send(fd, imagebufferdata, imagesize, 0);
    free(imagebufferdata);
}

/**
 * Validates the operation byte and the size of incoming data received over a
 * socket. Reads the operation byte and data size from the socket and checks
 * that:
 * - The operation byte is one of the valid values (0, 1, or 2).
 * - The data size is not zero and does not exceed the maximum allowed size.
 *
 * On validation failure, updates the server response with an appropriate error
 * message.
 *
 * @param fd         The socket file descriptor to read data from.
 * @param opByte     Pointer to a uint8_t to store the read operation byte.
 * @param dataSize   Pointer to a uint32_t to store the read data size.
 * @param maxSize    Maximum allowed data size.
 * @param serverRes  Pointer to the ServerResponse struct to update on errors.
 *
 * @return           Returns 1 if validation succeeds, 0 otherwise.
 *
 * REF: docstring written by chat-gpt
 */
static int validate_operation(int fd, uint8_t* opByte, uint32_t* dataSize,
        uint32_t maxSize, ServerResponse* serverRes)
{
    if (read_full(fd, opByte, 1) != 1) {
        serverRes->dataSize = strlen("invalid message");
        serverRes->data = (uint8_t*)"invalid message";
        return 0;
    }
    if (*opByte != 0 && *opByte != 1 && *opByte != 2) {
        serverRes->dataSize = strlen("invalid operation type");
        serverRes->data = (uint8_t*)"invalid operation type";
        return 0;
    }
    if (read_full(fd, dataSize, MAGIC_NUM_4) != 1) {
        serverRes->dataSize = strlen("invalid message");
        serverRes->data = (uint8_t*)"invalid message";
        return 0;
    }
    if (*dataSize == 0) {
        serverRes->dataSize = strlen("image is 0 bytes");
        serverRes->data = (uint8_t*)"image is 0 bytes";
        return 0;
    }
    if (*dataSize > maxSize) {
        serverRes->dataSize = strlen("image too large");
        serverRes->data = (uint8_t*)"image too large";
        return 0;
    }
    return 1;
}

/**
 * Handles an invalid client request by incrementing the invalid request count
 * in the provided Stats structure with thread safety, sets the server response
 * operation type to an error code (3), and sends the error response back to the
 * client.
 *
 * @param stats      Pointer to the Stats structure containing server
 * statistics.
 * @param fd         Socket file descriptor to send the error response on.
 * @param serverRes  Pointer to the ServerResponse struct to modify and send.
 *
 * REF: docstring written by chat-gpt. Function brocken down using AI.
 */
static void handle_invalid_request(
        Stats* stats, int fd, ServerResponse* serverRes)
{
    pthread_mutex_lock(&stats->statsMutex);
    stats->invalidRequests++;
    pthread_mutex_unlock(&stats->statsMutex);
    serverRes->optype = MAGIC_NUM_3; // Error response
    send_client_data(fd, serverRes);
}

/**
 * Processes the client operation based on the operation byte received.
 * Supports face detection (opByte == 0) and face replacement (opByte == 1).
 * For face replacement, reads the replacement image data from the socket.
 * Updates server statistics for detect and replace requests with thread safety.
 * Access to the image file is protected by a semaphore during processing.
 *
 * @param opByte         Operation byte indicating the requested operation.
 * @param fd             Socket file descriptor to read additional data if
 * needed.
 * @param detectData     Pointer to the image data for detection or replacement.
 * @param dataSize       Size of the detectData buffer.
 * @param protectfile    Semaphore to control concurrent file access.
 * @param stats          Pointer to the Stats structure to update request
 * counts.
 * @param serverRes      Pointer to the ServerResponse struct for face detection
 * output.
 *
 * @return               Returns 1 if operation succeeded, 0 otherwise.
 *
 * REF: docstring written by chat-gpt. Function brocken down using AI.
 */
static int process_operation(uint8_t opByte, int fd, uint8_t* detectData,
        uint32_t dataSize, sem_t* protectfile, Stats* stats,
        ServerResponse* serverRes)
{
    int success = 0;
    uint8_t* replaceData = NULL;
    uint32_t replaceDataSize = 0;
    sem_wait(protectfile);
    write_to_temp_image(detectData, dataSize);
    if (opByte == 1) { // Face replace
        if (read_full(fd, &replaceDataSize, MAGIC_NUM_4) == 1
                && replaceDataSize > 0) {
            replaceData = malloc(replaceDataSize);
            if (replaceData
                    && read_full(fd, replaceData, replaceDataSize) == 1) {
                int result = replace_image_logic(replaceData, replaceDataSize);
                success = (result == 0);
                pthread_mutex_lock(&stats->statsMutex);
                stats->replaceRequests++;
                pthread_mutex_unlock(&stats->statsMutex);
            }
        }
    } else if (opByte == 0) { // Face detect
        detect_faces(serverRes, &success);
        pthread_mutex_lock(&stats->statsMutex);
        stats->detectRequests++;
        pthread_mutex_unlock(&stats->statsMutex);
    }
    sem_post(protectfile);
    if (replaceData) {
        free(replaceData);
    }
    return success;
}

/**
 * Sends a response to the client based on the success status of the requested
 * operation. If the operation was unsuccessful, increments the invalid request
 * count and sets the response operation type to an error code (3). If
 * successful, sets the response operation type to success (2), updates the
 * final image in a thread-safe manner, and sends the response to the client.
 *
 * @param fd           Socket file descriptor to send the response through.
 * @param serverRes    Pointer to the ServerResponse struct containing response
 * data.
 * @param success      Integer indicating whether the operation succeeded
 * (non-zero) or failed (0).
 * @param protectfile  Semaphore to control concurrent access to the image
 * resource.
 * @param stats        Pointer to the Stats structure for updating server
 * statistics.
 *
 * REF: docstring written by chat-gpt. Function brocken down by AI.
 */
static void send_response(int fd, ServerResponse* serverRes, int success,
        sem_t* protectfile, Stats* stats)
{
    if (!success) {
        pthread_mutex_lock(&stats->statsMutex);
        stats->invalidRequests++;
        pthread_mutex_unlock(&stats->statsMutex);
        serverRes->optype = MAGIC_NUM_3;
    } else {
        serverRes->optype = 2;
        sem_wait(protectfile);
        set_final_image(serverRes);
        sem_post(protectfile);
    }
    send_client_data(fd, serverRes);
}

/**
 * Updates client connection statistics by decrementing the count of currently
 * connected clients and incrementing the total number of clients served.
 * Uses mutex locking to ensure thread safety.
 *
 * @param stats  Pointer to the Stats structure containing client statistics.
 *
 * REF: docstring written by chat-gpt
 */
static void update_client_stats(Stats* stats)
{
    pthread_mutex_lock(&stats->statsMutex);
    stats->connectedClients--;
    stats->overallClients++;
    pthread_mutex_unlock(&stats->statsMutex);
}

/**
 * Thread function to handle incoming client data over a socket connection.
 * Continuously reads data from the client, validates the operation request,
 * processes face detection or replacement operations, sends responses back,
 * and updates server statistics. Handles invalid requests and cleans up
 * resources appropriately before terminating the thread.
 *
 * This function runs in an infinite loop until the connection is closed or
 * an error occurs. It manages concurrency using semaphores and mutexes.
 *
 * @param arg  Pointer to ThreadArgs struct containing parameters such as:
 *             - stats: Pointer to server statistics.
 *             - fd: File descriptor for the client socket.
 *             - maxSize: Maximum allowed size for incoming data.
 *             - protectFile: Semaphore to control access to shared image
 * resource.
 *             - connectionSemaphore: Semaphore to limit active connections.
 *
 * @return NULL upon thread termination.
 *
 * REF: docstring written by chat-gpt. Function brocken down using AI.
 */
void* read_client_data(void* arg)
{
    ThreadArgs* args = (ThreadArgs*)arg;
    Stats* stats = args->stats;
    int fd = args->fd;
    uint32_t maxSize = args->maxSize;
    sem_t* protectfile = args->protectFile;
    sem_t* connectionSemaphore = args->connectionSemaphore;
    pthread_mutex_lock(&stats->statsMutex);
    stats->connectedClients++;
    pthread_mutex_unlock(&stats->statsMutex);
    free(arg);
    while (1) {
        uint32_t prefixStorage;
        ServerResponse serverRes = {0};
        if (read_full(fd, &prefixStorage, MAGIC_NUM_4) != 1) {
            break;
        }
        serverRes.prefix = prefixStorage;
        if (prefixStorage != PREFIX) {
            send_error_image(fd);
            break;
        }
        uint8_t opByte;
        uint32_t dataSize;
        if (!validate_operation(fd, &opByte, &dataSize, maxSize, &serverRes)) {
            handle_invalid_request(stats, fd, &serverRes);
            break;
        }
        uint8_t* detectData = malloc(dataSize);
        if (!detectData || read_full(fd, detectData, dataSize) != 1) {
            if (detectData) {
                free(detectData);
            }
            break;
        }
        int success = process_operation(opByte, fd, detectData, dataSize,
                protectfile, stats, &serverRes);
        send_response(fd, &serverRes, success, protectfile, stats);
        free(detectData);
    }
    update_client_stats(stats);
    if (connectionSemaphore) {
        sem_post(connectionSemaphore);
    }
    close(fd);
    return NULL;
}

/**
 * Thread entry function that simply calls read_client_data to handle
 * all client interactions, then returns NULL on completion.
 *
 * @param arg Pointer to ThreadArgs structure containing client context.
 * @return NULL when the thread terminates.
 */
void* client_thread(void* arg)
{
    read_client_data(arg);
    return NULL;
}

/**
 * Main server loop that accepts incoming client connections and
 * spawns a detached thread to handle each client.
 *
 * Uses a semaphore to limit the maximum number of concurrent connections.
 * If maxConnections is 0, the semaphore is initialized with a large value,
 * effectively allowing unlimited connections.
 *
 * For each accepted connection, it allocates and initializes a ThreadArgs
 * struct with the client socket fd, shared resources, and server statistics,
 * then creates a detached thread running client_thread to process the client.
 *
 * Hostname of the client is resolved and logged if possible.
 *
 * @param fdServer File descriptor of the listening server socket.
 * @param protectFile Semaphore protecting shared file resources during
 * processing.
 * @param stats Pointer to the server statistics struct.
 * @param maxSize Maximum size allowed for incoming client data.
 * @param maxConnections Maximum number of concurrent client connections
 * allowed.
 */
void process_connections(int fdServer, sem_t* protectFile, Stats* stats,
        uint32_t maxSize, int maxConnections)
{
    int fd;
    struct sockaddr_in fromAddr;
    socklen_t fromAddrSize;
    ConnectionLimiter limiter;
    limiter.maxConnections = maxConnections;
    int semValue = (maxConnections == 0) ? MAGIC_NUM_10000 : maxConnections;
    sem_init(&limiter.connectionSemaphore, 0, semValue);
    while (1) {
        fromAddrSize = sizeof(struct sockaddr_in);
        if (maxConnections > 0) {
            sem_wait(&limiter.connectionSemaphore);
        }
        fd = accept(fdServer, (struct sockaddr*)&fromAddr, &fromAddrSize);
        if (fd < 0) {
            perror("Error accepting connection");
            if (maxConnections > 0) {
                sem_post(&limiter.connectionSemaphore);
            }
            continue; // Don't exit, just try again
        }
        ThreadArgs* threadargs = malloc(sizeof(ThreadArgs));
        threadargs->fd = fd;
        threadargs->protectFile = protectFile;
        threadargs->stats = stats;
        threadargs->maxSize = maxSize;
        threadargs->connectionSemaphore
                = (maxConnections > 0) ? &limiter.connectionSemaphore : NULL;
        char hostname[NI_MAXHOST];
        int error = getnameinfo((struct sockaddr*)&fromAddr, fromAddrSize,
                hostname, NI_MAXHOST, NULL, 0, 0);
        if (error) {
            fprintf(stderr, "Error getting hostname: %s\n",
                    gai_strerror(error));
        }
        pthread_t threadID;
        pthread_create(&threadID, NULL, client_thread, threadargs);
        pthread_detach(threadID);
    }
}

/**
 * Signal handling thread function that waits for SIGHUP signals.
 *
 * When a SIGHUP signal is received, it locks the stats mutex,
 * prints various server statistics (connected clients, completed clients,
 * face detection and replacement requests, invalid requests) to stderr,
 * then unlocks the mutex.
 *
 * This function runs indefinitely, waiting on signals.
 *
 * @param arg Pointer to Stats structure to access server statistics.
 * @return Never returns (runs infinite loop). Sighandler usage was learned
 * through man page online (see toolHistory.txt)
 */
void* sig_handler(void* arg)
{
    Stats* stats = (Stats*)arg;
    sigset_t signalset;
    int sig;
    int s;
    sigemptyset(&signalset);
    sigaddset(&signalset, SIGHUP);
    for (;;) {
        s = sigwait(&signalset, &sig);
        if (s == 0 && sig == SIGHUP) {
            pthread_mutex_lock(&stats->statsMutex);
            fprintf(stderr, "Clients connected: %u\n", stats->connectedClients);
            fprintf(stderr, "Completed clients: %u\n", stats->overallClients);
            fprintf(stderr, "Face detect requests: %u\n",
                    stats->detectRequests);
            fprintf(stderr, "Face replace requests: %u\n",
                    stats->replaceRequests);
            fprintf(stderr, "Invalid requests: %u\n", stats->invalidRequests);
            fflush(stderr);
            pthread_mutex_unlock(&stats->statsMutex);
        }
    }
}

/**
 * Main entry point for the server application.
 *
 * Sets up signal handling for SIGHUP to print server stats,
 * initializes semaphores and server statistics,
 * parses command-line arguments,
 * opens a listening socket on the specified port,
 * and enters the main connection processing loop.
 *
 * @param argc Argument count.
 * @param argv Argument vector.
 * @return Exit status (0 for success, nonzero on failure).
 */
int main(int argc, char* argv[])
{
    Arguments args;
    sem_t protectFile;
    sigset_t signalSet;
    pthread_t signalThread;
    Stats stats = {0, 0, 0, 0, 0, PTHREAD_MUTEX_INITIALIZER};
    sem_init(&protectFile, 0, 1);
    sigemptyset(&signalSet);
    sigaddset(&signalSet, SIGHUP);
    pthread_sigmask(SIG_BLOCK, &signalSet, NULL);
    pthread_create(&signalThread, NULL, sig_handler, &stats);
    initalise_arguments(&args);
    check_validity_arguments(argc, argv, &args);
    char portStr[MAGIC_NUM_6];
    snprintf(portStr, sizeof(portStr), "%d", args.portNum);
    int fdServer = open_listen(portStr);
    process_connections(
            fdServer, &protectFile, &stats, args.maxSize, args.maxConn);
}
