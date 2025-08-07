#include "sd.h"

#define BUFFER_LEN      80

#define FS_NAME         "sd0"

static struct msp3223_t *_display;

bool sd_init(struct msp3223_t *display)
{
    _display = display;

    return true;
}

bool sd_test()
{
    FF_Disk_t *pxDisk = NULL;

    pxDisk = FF_SDDiskInit(FS_NAME);
    if(pxDisk != NULL)
    {
        printf("Init disk: SUCCESS\n");

        FF_Error_t ret = FF_SDDiskMount(pxDisk);
        if (FF_isERR(ret) == pdFALSE) {
            printf("Mount disk: SUCCESS\n");

            if (FF_FS_Add("/"FS_NAME, pxDisk) != 0)
            {
                if (ff_chdir(FS_NAME) != 0)
                    printf("ff_chdir failed: %s (%d)\n", strerror(stdioGET_ERRNO()),
                                                        stdioGET_ERRNO());

                char *buffer = (char *)pvPortMalloc(BUFFER_LEN);

                if (buffer != NULL) {
                    memset(buffer, 0, BUFFER_LEN);

                    if (ff_getcwd(buffer, BUFFER_LEN) != NULL)
                        printf("Current working directory is <%s>\n", buffer);

                    FF_FindData_t *pxFindStruct;
                    const char *pcAttrib, 
                                *pcWritableFile = "Writable file", 
                                *pcReadOnlyFile = "Read only file", 
                                *pcDirectory = "Directory";
                    
                    pxFindStruct = (FF_FindData_t *)pvPortMalloc(sizeof(FF_FindData_t));

                    /* FF_FindData_t must be cleared to 0. */
                    memset(pxFindStruct, 0, sizeof(FF_FindData_t));
                    
                    /* The first parameter to ff_findfist() is the directory being searched. Do
                        not add wildcards to the end of the directory name. */
                    if( ff_findfirst( buffer, pxFindStruct ) == 0 )
                    {
                        printf("Scanning directory %s\n", buffer);

                        do
                        {
                            /* Point pcAttrib to a string that describes the file. */
                            if( (pxFindStruct->ucAttributes & FF_FAT_ATTR_DIR) != 0)
                            {
                                pcAttrib = pcDirectory;
                            }
                            else if(pxFindStruct->ucAttributes & FF_FAT_ATTR_READONLY)
                            {
                                pcAttrib = pcReadOnlyFile;
                            }
                            else
                            {
                                pcAttrib = pcWritableFile;
                            }
                    
                            /* Print the files name, size, and attribute string. */
                            printf("%s: \"%s\" (%d bytes)\n", pcAttrib,
                                                        pxFindStruct->pcFileName,
                                                        pxFindStruct->ulFileSize);
                    
                        } while(ff_findnext(pxFindStruct) == 0);
                    }
                    else
                    {
                        printf("Directory %s is empty\n", buffer);
                    }

                    vPortFree(buffer);
                }

                FF_FS_Remove("/"FS_NAME);
                printf("Removed filesystem\n");
            }

            FF_Unmount(pxDisk);

            printf("Unmounted disk\n");
        } else {
            printf("Mount disk: FAILURE\n"
                    "Error message: %s (%d)", (const char *)FF_GetErrMessage(ret), ret);
        }

        FF_SDDiskDelete(pxDisk);

        printf("Deleted disk\n");
    }
    else
        printf("Init disk: FAILURE\n");

    return true;
}