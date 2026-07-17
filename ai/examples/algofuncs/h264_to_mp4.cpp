
#if 0
#include "h264_to_mp4.h"
// typedef struct MP4Handle_D
// {
// 	MP4FileHandle hMp4file;
// 	int m_nWidth;
// 	int m_nHeight;
// 	int m_nFrameRate;
// 	int m_nTimeScale;
// }MP4Handle;

int CreateMP4File(const char *pFileName,MP4Handle *handle)
{
	if(pFileName == NULL)
	{
		return -1;
	}
	// create mp4 file
	handle->hMp4File = MP4Create(pFileName,0);
	if (handle->hMp4File == MP4_INVALID_FILE_HANDLE)
	{
		printf("ERROR:Open file fialed.\n");
		return -1;
	}
	handle->m_nWidth = 1920;
	handle->m_nHeight = 1080;
	handle->m_nTimeScale = 90000;// 90000   9000000
	handle->m_nFrameRate = 10; //25
	handle->videoId = 0;
	MP4SetTimeScale(handle->hMp4File, handle->m_nTimeScale);
	return 0;
}


void CloseMP4File(MP4Handle *handle)
{
	if(handle->hMp4File)
	{
		// printf("----------------CloseMP4File --------------\n");
		MP4Close(handle->hMp4File,0);
		handle->hMp4File = NULL;
		memset(handle,0,sizeof(MP4Handle));
	}
}

#if 0  //General version
int getNalu_buf(unsigned char *pbuf , unsigned char *pNalu,int length)
{
    unsigned char c;
    int pos = 0;
    int len;

   
    // if((len = fread(pNalu, 1, 4, pFile)) <= 0)
    //     return -1;
    pNalu[0] = pbuf[0];
    pNalu[1] = pbuf[1];
    pNalu[2] = pbuf[2];
    pNalu[3] = pbuf[3];
    //printf("len: %d buf0-3: 0x%02x  0x%02x  0x%02x  0x%02x\n",length,pbuf[0],pbuf[1],pbuf[2],pbuf[3]);
	//printf("len: %d buf4-7: 0x%02x  0x%02x  0x%02x  0x%02x\n",length,pbuf[4],pbuf[5],pbuf[6],pbuf[7]);

    if(pNalu[0] != 0 || pNalu[1] != 0 || pNalu[2] != 0 || pNalu[3] != 1)
        return -1;

    pos = 4;

    while(1)
    {
        if(pos >= length)
        {
            break;
        }

        pNalu[pos] = pbuf[pos];
        
        if(pNalu[pos-3] == 0 && pNalu[pos-2] == 0 && pNalu[pos-1] == 0 && pNalu[pos] == 1)
        {
          //  fseek(pFile, -4, SEEK_CUR);
            
            pos -= 4;
           // pbuf += pos;
           printf("-----pos = %d\n",pos);
            break;
        }

        pos++;
    }

    len = pos+1;

    return len;
}

static int writeFlag = 0;
static int writeFlag1 = 0;
int WriteH264File(MP4Handle *handle,const char* pH264,int length)
{	
	int i= 0;
	int templen = 0;
	int vaildlen = 0;
	unsigned char *pNalu = NULL;
	unsigned char naluType;
	int addStream = 1;
	int pos = 0;

	unsigned char pBuf[1024*1024] = {0};

	// mp4test++;
    //             char h264name[64] = {0};
    //             sprintf(h264name,"%s%d_%s","/root/app/video/",mp4test,"stream.h264");
    //              FILE *pFile = NULL;
    //              pFile = fopen(h264name,"wb");
    //             if(pFile == NULL)
    //             {
    //                 return -1;
    //             }     
	// 			  printf("path: %s\n",h264name);
    //             fwrite(pBuf,1, len, pFile);
	// fclose(pFile);


//	printf("len: %d buf0-3: 0x%02x  0x%02x  0x%02x  0x%02x\n",length,pBuf[0],pBuf[1],pBuf[2],pBuf[3]);
	// printf("len: %d buf4-7: 0x%02x  0x%02x  0x%02x  0x%02x\n",length,pBuf[4],pBuf[5],pBuf[6],pBuf[7]);

	// printf("len: %d bufe-e: 0x%02x 0x%02x  0x%02x  0x%02x\n",length,pBuf[length-4],pBuf[length-3],pBuf[length-2],pBuf[length-1]);
	//printf("length = %d\n",length);

	if(length < 4){
		printf("h264 length too short!\n");
		return -1;	
	}
		
    printf(" length = %d\n",length);
	while(1)
	{

		if(templen >= length)
            break;

        vaildlen = getNalu_buf(pH264+(templen), pBuf,(length -templen));
       
        if (pBuf[0] != 0 || pBuf[1] != 0 || pBuf[2] != 0 || pBuf[3] != 1)
            continue;
    
        templen += vaildlen;
       // printf("len = %d tmplen = %d\n",vaildlen,templen);
		//printf("len: %d buf0-3: 0x%02x  0x%02x  0x%02x  0x%02x\n",length,pBuf[templen],pBuf[templen+1],pBuf[templen+2],pBuf[templen+3]);
		
		
		vaildlen = vaildlen-4;
		pNalu = pBuf+4;
        naluType = pNalu[0]&0x1F;

		//printf("naluType: 0x%x  vaildlen: %d  videoId: %d \n ",naluType,vaildlen,handle->videoId);
		switch (naluType)
			{
				case 0x07: // SPS
			//	if(writeFlag == 1)
				//	break;
			//	printf("------------------------------------\n");
			//	printf("sps(%d)\n", vaildlen);
					if (addStream)
					{
						handle->videoId = MP4AddH264VideoTrack
								(handle->hMp4File, 
								handle->m_nTimeScale,              // 一秒钟多少timescale
								handle->m_nTimeScale/handle->m_nFrameRate, // 每个帧有多少个timescale
								handle->m_nWidth,                  // width
								handle->m_nHeight,                 // height
								pNalu[1],               // sps[1] AVCProfileIndication
								pNalu[2],               // sps[2] profile_compat
								pNalu[3],               // sps[3] AVCLevelIndication
								3);                     // 4 bytes length before each NAL unit
						if ( handle->videoId == MP4_INVALID_TRACK_ID)
						{
							printf("Error:Can't add track.\n");
							return -1;
						}
						
						MP4SetVideoProfileLevel(handle->hMp4File, 0x1); //Simple Profile @ Level 3

						addStream = 0;
					}

					MP4AddH264SequenceParameterSet(handle->hMp4File,  handle->videoId, pNalu, vaildlen);
				//	writeFlag = 1;


					break;
				
				case 0x08: // PPS
			//	if(writeFlag1 == 1)
			//		break;
			//	writeFlag1 = 1;
			//	printf("pps(%d)\n", vaildlen);
					MP4AddH264PictureParameterSet(handle->hMp4File,  handle->videoId, pNalu, vaildlen);
					break;

				default:
			//	printf("slice(%d)\n", vaildlen);
					pBuf[0] = (vaildlen>>24)&0xFF;
					pBuf[1] = (vaildlen>>16)&0xFF;
					pBuf[2] = (vaildlen>>8)&0xFF;
					pBuf[3] = (vaildlen>>0)&0xFF;
					if ( handle->videoId == MP4_INVALID_TRACK_ID) //bug 
					{
						// printf("Error:Can't add track.\n");
						//  return 0;
					}
					MP4WriteSample(handle->hMp4File,  handle->videoId, pBuf, vaildlen+4, MP4_INVALID_DURATION, 0, 1);
					// MP4WriteSample(handle->hMp4File,  handle->videoId, data, datalen, MP4_INVALID_DURATION, 0, 1);
					break;
			}
		}

	return 0;

}



//hisi3559A
#else

int WriteH264File(MP4Handle *handle,const char* pH264,int length)
{	


	int i= 0;
	int templen = 0;
	int vaildlen = 0;
	unsigned char *pNalu = NULL;
	unsigned char naluType;
	int addStream = 1;
	int pos = 0;

	unsigned char *pBuf = pH264;

	// mp4test++;
    //             char h264name[64] = {0};
    //             sprintf(h264name,"%s%d_%s","/root/app/video/",mp4test,"stream.h264");
    //              FILE *pFile = NULL;
    //              pFile = fopen(h264name,"wb");
    //             if(pFile == NULL)
    //             {
    //                 return -1;
    //             }     
	// 			  printf("path: %s\n",h264name);
    //             fwrite(pBuf,1, len, pFile);
	// fclose(pFile);


	// printf("len: %d buf0-3: 0x%02x  0x%02x  0x%02x  0x%02x\n",length,pBuf[0],pBuf[1],pBuf[2],pBuf[3]);
	// printf("len: %d buf4-7: 0x%02x  0x%02x  0x%02x  0x%02x\n",length,pBuf[4],pBuf[5],pBuf[6],pBuf[7]);

	// printf("len: %d bufe-e: 0x%02x 0x%02x  0x%02x  0x%02x\n",length,pBuf[length-4],pBuf[length-3],pBuf[length-2],pBuf[length-1]);
	printf("length = %d\n",length);

	if(length < 4)
		return -1;	

	if(pBuf[0] != 0 || pBuf[1] != 0 || pBuf[2] != 0 || pBuf[3] != 1)
        return -1;

	
		
	vaildlen = length-4;
	pNalu = pBuf+4;
    naluType = pNalu[0]&0x1F;
	
	// printf("naluType: 0x%x  vaildlen: %d  videoId: %d \n ",naluType,vaildlen,handle->videoId);
	switch (naluType)
	{
		case 0x07: // SPS
			// printf("------------------------------------\n");
			// printf("sps(%d)\n", vaildlen);
			if (addStream)
			{
				handle->videoId = MP4AddH264VideoTrack
						(handle->hMp4File, 
						handle->m_nTimeScale,              // 一秒钟多少timescale
						handle->m_nTimeScale/handle->m_nFrameRate,    // 每个帧有多少个timescale
						handle->m_nWidth,                  // width
						handle->m_nHeight,                 // height
						pNalu[1],               // sps[1] AVCProfileIndication
						pNalu[2],               // sps[2] profile_compat
						pNalu[3],               // sps[3] AVCLevelIndication
						3);                     // 4 bytes length before each NAL unit
				if ( handle->videoId == MP4_INVALID_TRACK_ID)
				{
					printf("Error:Can't add track.\n");
					return -1;
				}
						
				MP4SetVideoProfileLevel(handle->hMp4File, 0x01); //Simple Profile @ Level 3

				addStream = 0;
			}

			MP4AddH264SequenceParameterSet(handle->hMp4File,  handle->videoId, pNalu, vaildlen);

			break;
				
		case 0x08: // PPS
			// printf("pps(%d)\n", vaildlen);
			MP4AddH264PictureParameterSet(handle->hMp4File,  handle->videoId, pNalu, vaildlen);
			break;

		default:
			printf("slice(%d)\n", vaildlen);
		/*	pBuf[0] = (vaildlen>>24)&0xFF;
			pBuf[1] = (vaildlen>>16)&0xFF;
			pBuf[2] = (vaildlen>>8)&0xFF;
			pBuf[3] = (vaildlen>>0)&0xFF;
		*/
			int datalen = vaildlen + 4;
			unsigned char *data = new unsigned char[datalen];
			// MP4 Nalu前四个字节表示Nalu长度
			data[0] = (vaildlen>>24)&0xFF;
			data[1] = (vaildlen>>16)&0xFF;
			data[2] = (vaildlen>>8)&0xFF;
			data[3] = (vaildlen)&0xFF;
			memcpy(data+4,pNalu,vaildlen);
			
			// if ( handle->videoId == MP4_INVALID_TRACK_ID) //bug  
			// {
			// 	// printf("Error:Can't add track.\n");
			// 	delete[] data;
			// 	//return 0;
			// }
			int ret = MP4WriteSample(handle->hMp4File,  handle->videoId, data, datalen, MP4_INVALID_DURATION, 0, 1);
			printf("ret = %d\n",ret);
			delete[] data;
		//	MP4WriteSample(handle->hMp4File,  handle->videoId, pBuf, vaildlen+4, MP4_INVALID_DURATION, 0, 1);
			break;
	}
	

	return 0;

}
#endif 
//u32OneStreamBuffer=1 表示单包模式  ----  59A Encode  H264 frame 
/* I frame sps pps 
00000000  00 00 00 01 67 4d 00 2a  96 35 40 f0 04 4f cb 37  |....gM.*.5@..O.7|
00000010  01 01 01 02 00 00 00 01  68 ee 3c 80 00 00 00 01  |........h.<.....|
00000020  06 e5 01 12 80 00 00 00  00 00 00 00 00 00 00 00  |................|
00000030  00 00 00 00 00 00 00 00  00 00 00 00 00 00 00 00  |................|
00000040  80 00 00 00 38 00 00 00  08 00 00 00 01 00 00 00  |....8...........|
00000050  00 00 00 00 00 00 00 00  00 00 04 00 80 ff ff ff  |................|
00000060  20 75 13 3b c0 ff ff ff  70 bb a4 01 80 ff ff ff  | u.;....p.......|
00000070  00 70 b3 0b 80 ff ff ff  a8 75 13 3b c0 ff ff ff  |.p.......u.;....|
00000080  00 00 00 01 68 ee 3c 80  00 00 00 01 06 e5 01 12  |....h.<.........|
00000090  80 00 00 00 00 00 00 00  00 00 00 00 00 00 00 00  |................|
000000a0  00 00 00 00 00 00 00 00  00 00 00 00 00 00 00 00  |................|
.....

 B frame P frame
00000000  00 00 00 01 61 e0 20 00  39 2f 00 de 46 d7 36 97  |....a. .9/..F.6.|
00000010  55 47 ec 55 93 94 a8 6b  9d da d5 5f 7b 93 3c 24  |UG.U...k..._{.<$|
00000020  01 13 56 9d e3 e7 00 5e  86 f4 4b 79 f5 d2 6f f2  |..V....^..Ky..o.|
00000030  d5 f8 66 29 fa 89 c4 bb  f0 cb 5d 96 cc 65 72 19  |..f)......]..er.|
00000040  34 71 2b 47 48 96 cb dd  44 db e2 ca 1e 57 e8 c3  |4q+GH...D....W..|
00000050  a2 57 6d 02 25 41 fc 20  00 17 fd b6 aa d6 2b fc  |.Wm.%A. ......+.|
00000060  3b ee 45 4b ed 86 ec 37  e0 e8 72 df ac ca d8 56  |;.EK...7..r....V|
00000070  aa 45 9c 56 b5 90 2e 93  af 68 2a 61 de 13 36 c6  |.E.V.....h*a..6.|
00000080  40 7f 87 5d f9 08 e5 d1  6e c9 05 0d ac 21 f4 bb  |@..]....n....!..|
00000090  10 eb 5a 66 52 9d 4a b7  8f 83 8c cf a0 cf 26 f0  |..ZfR.J.......&.|
000000a0  ab 44 19 d6 f5 ef 6e b0  3c e5 96 eb 29 00 e8 e3  |.D....n.<...)...|
000000b0  67 84 ad 51 98 93 bf 94  0a ad c4 6f 9c 89 18 c5  |g..Q.......o....|
000000c0  db 61 39 a8 61 b8 df 6a  2e 6f 8a ca 57 c8 d7 2b  |.a9.a..j.o..W..+|
000000d0  8f 7e fe 6e 4c 41 e5 4c  68 06 13 68 64 a5 ff dd  |.~.nLA.Lh..hd...|
000000e0  81 f6 0f 16 a8 6e 96 00  9c 69 70 c8 b0 30 86 c2  |.....n...ip..0..|
000000f0  f2 12 e2 7b f9 0e 95 fb  55 34 4c 81 a5 5f 5d f2  |...{....U4L.._].|
00000100  96 c0 41 ab 84 10 8a c3  cc 39 82 f3 aa a8 ab 78  |..A......9.....x|
00000110  89 7c c9 8b 90 4c ac 31  88 fe 61 71 81 c8 b8 84  |.|...L.1..aq....|
00000120  a1 48 ea 03 3f 2c a3 0f  00 03 c2 21 1d e1 c2 48  |.H..?,.....!...H|
00000130  58 03 a7 cd 1c f2 99 44  8d 7d 8b d0 80 19 22 c7  |X......D.}....".|
00000140  7d 83 fc 1d 08 d4 bb ad  9f 29 82 58 9d 9e ef f8  |}........).X....|
00000150  f3 87 21 26 12 68 b5 7b  d8 b5 eb c3 e8 39 00 80  |..!&.h.{.....9..|
00000160  15 d5 a1 4a 65 8f 06 47  50 d5 e6 e6 11 45 94 34  |...Je..GP....E.4|
00000170  78 b3 a0 37 c8 b5 e5 ba  c0 10 62 e5 6f a9 3f 99  |x..7......b.o.?.|

*/
#endif 


#include "h264_to_mp4.h"

#if 0
int getNalu(FILE *pFile, unsigned char *pNalu)
{
    unsigned char c;
    int pos = 0;
    int len;

    if(!pFile)
        return -1;

    if((len = fread(pNalu, 1, 4, pFile)) <= 0)
        return -1;

    if(pNalu[0] != 0 || pNalu[1] != 0 || pNalu[2] != 0 || pNalu[3] != 1)
        return -1;

    pos = 4;

    while(1)
    {
        if(feof(pFile))
            break;

        pNalu[pos] = fgetc(pFile);
        
        if(pNalu[pos-3] == 0 && pNalu[pos-2] == 0 && pNalu[pos-1] == 0 && pNalu[pos] == 1)
        {
            fseek(pFile, -4, SEEK_CUR);
            pos -= 4;
            break;
        }

        pos++;
    }

    len = pos+1;

    return len;
}


int packet2Mp4(const char *inputFile, const char *outputFiles)
{
    FILE *pIn = NULL;
    unsigned char *pBuf = malloc(1024*1024);
    unsigned char *pNalu = NULL;
    unsigned char naluType;
    int len;
    int num = 0;
    MP4FileHandle pHandle = NULL;
    MP4TrackId videoId;
	int width = 1920;
	int height = 1080;
	int frameRate = 12;
	int timeScale = 90000;
    int addStream = 1;

    pIn = fopen(inputFile, "rb");
    if(!pIn)
        return -1;

    pHandle = MP4Create(outputFiles, 0);
    if(pHandle == MP4_INVALID_FILE_HANDLE)
    {
		printf("ERROR:Create mp4 handle fialed.\n");
		return -1;
    }

    MP4SetTimeScale(pHandle, timeScale);

    while(1)
    {
        len = getNalu(pIn, pBuf);
        if (len <= 0)
            break;

        if (pBuf[0] != 0 || pBuf[1] != 0 || pBuf[2] != 0 || pBuf[3] != 1)
            continue;

        len -= 4;
        pNalu = pBuf+4;
        naluType = pNalu[0]&0x1F;

        switch (naluType)
        {
            case 0x07: // SPS
                printf("------------------------------------\n");
                printf("sps(%d)\n", len);
                if (addStream)
                {
                    videoId = MP4AddH264VideoTrack
                            (pHandle, 
                            timeScale,              // 一秒钟多少timescale
                            timeScale/frameRate,    // 每个帧有多少个timescale
                            width,                  // width
                            height,                 // height
                            pNalu[1],               // sps[1] AVCProfileIndication
                            pNalu[2],               // sps[2] profile_compat
                            pNalu[3],               // sps[3] AVCLevelIndication
                            3);                     // 4 bytes length before each NAL unit
                    if (videoId == MP4_INVALID_TRACK_ID)
                    {
                        printf("Error:Can't add track.\n");
                        return -1;
                    }
                    
                    MP4SetVideoProfileLevel(pHandle, 0x7F);

                    addStream = 0;
                }

                MP4AddH264SequenceParameterSet(pHandle, videoId, pNalu, len);

                break;
            
            case 0x08: // PPS
                printf("pps(%d)\n", len);
                MP4AddH264PictureParameterSet(pHandle, videoId, pNalu, len);
                break;

            default:
                printf("slice(%d)\n", len);
                pBuf[0] = (len>>24)&0xFF;
                pBuf[1] = (len>>16)&0xFF;
                pBuf[2] = (len>>8)&0xFF;
                pBuf[3] = (len>>0)&0xFF;

                MP4WriteSample(pHandle, videoId, pBuf, len+4, MP4_INVALID_DURATION, 0, 1);

                break;
        }
}

    free(pBuf);
    fclose(pIn);
    MP4Close(pHandle, 0);

    return 0;
}
#endif

int getNalu_buf(unsigned char *pbuf , unsigned char *pNalu,int length)
{
    unsigned char c;
    int pos = 0;
    int len;

   
    // if((len = fread(pNalu, 1, 4, pFile)) <= 0)
    //     return -1;
    pNalu[0] = pbuf[0];
    pNalu[1] = pbuf[1];
    pNalu[2] = pbuf[2];
    pNalu[3] = pbuf[3];
 //   printf("len: %d buf0-3: 0x%02x  0x%02x  0x%02x  0x%02x\n",length,pbuf[0],pbuf[1],pbuf[2],pbuf[3]);
//	printf("len: %d buf4-7: 0x%02x  0x%02x  0x%02x  0x%02x\n",length,pbuf[4],pbuf[5],pbuf[6],pbuf[7]);

    if(pNalu[0] != 0 || pNalu[1] != 0 || pNalu[2] != 0 || pNalu[3] != 1)
        return -1;

    pos = 4;

    while(1)
    {
        if(pos >= length)
        {
            break;
        }

        pNalu[pos] = pbuf[pos];
        
        if(pNalu[pos-3] == 0 && pNalu[pos-2] == 0 && pNalu[pos-1] == 0 && pNalu[pos] == 1)
        {
          //  fseek(pFile, -4, SEEK_CUR);
            
            pos -= 4;
           // pbuf += pos;
        //    printf("-----pos = %d\n",pos);
            break;
        }

        pos++;
    }

    len = pos+1;

    return len;
}

int packet2Mp4(const char *inputFile, const char *outputFiles,char *algo)
{
    FILE *pIn = NULL;
    unsigned char *pBuf = malloc(1024*1024);
    unsigned char *pNalu = NULL;
    unsigned char naluType;
    int len;
    int num = 0;
    MP4FileHandle pHandle = NULL;
    MP4TrackId videoId;
	int width = 1280;
	int height = 720;
	int frameRate = 8;//10
	// int timeScale = 90000;
    int timeScale = 10000;//20000
    int addStream = 1;

    pIn = fopen(inputFile, "rb");
    if(!pIn){
		printf("fopen err\n");
        return -1;
	}
    pHandle = MP4Create(outputFiles, 0);
    if(pHandle == MP4_INVALID_FILE_HANDLE)
    {
		printf("ERROR:Create mp4 handle fialed.\n");
		return -1;
    }

    unsigned char inbuf[1024*1024*5] = {0};
    // unsigned char *inbuf = new unsigned char[1024*1024*10];

    int  length = 0;
    while(1)
    {
        int readlen = fread(inbuf+length, sizeof(unsigned char), 1024*1024*5-length, pIn);
        if(readlen <= 0 )
            break;
        length += readlen;
    }
    printf("length = %d\n",length);
    MP4SetTimeScale(pHandle, timeScale);

    //unsigned char *pBuf = inbuf;
    int pos = 0;
    int vaildlen = 0;
    int templen = 0;


    // if(pBuf[0] != 0 || pBuf[1] != 0 || pBuf[2] != 0 || pBuf[3] != 1){
    //     printf("format err\n");
    //         return -1;
    // }

    // printf("len: %d buf0-3: 0x%02x  0x%02x  0x%02x  0x%02x\n",length,pBuf[0],pBuf[1],pBuf[2],pBuf[3]);
	// printf("len: %d buf4-7: 0x%02x  0x%02x  0x%02x  0x%02x\n",length,pBuf[4],pBuf[5],pBuf[6],pBuf[7]);

    int tmplen = 0;
    while(1)
    {
        // len = getNalu(pIn, pBuf);
        if(tmplen >= length)
            break;
        // printf("length: %d\n",length);
        len = getNalu_buf(inbuf+(tmplen), pBuf,(length -tmplen));
       
        if (pBuf[0] != 0 || pBuf[1] != 0 || pBuf[2] != 0 || pBuf[3] != 1)
            continue;
    
        tmplen += len;
   //     printf("len = %d tmplen = %d\n",len,tmplen);
        // for(pos = templen+4;pos < length;pos++)
		// {
		// 	if(pBuf[pos-3] == 0 && pBuf[pos-2] == 0 && pBuf[pos-1] == 0 && pBuf[pos] == 1)
		// 	{
		// 		pos -= 3;
        //         printf("---------break   pos = %d\n",pos);
		// 		break;
	//	// 	}
		// }

		// printf("pos = %d\n",pos);
	//	printf("len: %d buf0-3: 0x%02x  0x%02x  0x%02x  0x%02x\n",length,pBuf[templen],pBuf[templen+1],pBuf[templen+2],pBuf[templen+3]);
		
		
		// vaildlen = length-4;
		// pNalu = pBuf+4;
        // naluType = pNalu[0]&0x1F;
		// templen = pos;

        len -= 4;
        
        pNalu = pBuf+4;
        naluType = pNalu[0]&0x1F;
	//   printf("naluType: 0x%x  vaildlen: %d  videoId: %d \n ",naluType,len,videoId);

        switch (naluType)
        {
            case 0x07: // SPS
                printf("------------------------------------\n");
                printf("sps(%d)\n", len);
                if (addStream)
                {
                    videoId = MP4AddH264VideoTrack
                            (pHandle, 
                            timeScale,              // 一秒钟多少timescale
                            timeScale/frameRate,    // 每个帧有多少个timescale
                            width,                  // width
                            height,                 // height
                            pNalu[1],               // sps[1] AVCProfileIndication
                            pNalu[2],               // sps[2] profile_compat
                            pNalu[3],               // sps[3] AVCLevelIndication
                            3);                     // 4 bytes length before each NAL unit
                    if (videoId == MP4_INVALID_TRACK_ID)
                    {
                        printf("Error:Can't add track.\n");
                        return -1;
                    }
                    
                    MP4SetVideoProfileLevel(pHandle, 0x7F);

                    addStream = 0;
                }

                MP4AddH264SequenceParameterSet(pHandle, videoId, pNalu, len);

                break;
            
            case 0x08: // PPS
              //  printf("pps(%d)\n", len);
                MP4AddH264PictureParameterSet(pHandle, videoId, pNalu, len);
                break;

            default:
            //    printf("slice(%d)\n", len);
                pBuf[0] = (len>>24)&0xFF;
                pBuf[1] = (len>>16)&0xFF;
                pBuf[2] = (len>>8)&0xFF;
                pBuf[3] = (len>>0)&0xFF;

                MP4WriteSample(pHandle, videoId, pBuf, len+4, MP4_INVALID_DURATION, 0, 1);

                break;
        }
   
    }

    free(pBuf);
    fclose(pIn);
    MP4Close(pHandle, 0);

    return 0;
}
int WriteH264File(char *h264Name,char *mp4Name)
{
	if (packet2Mp4(h264Name, mp4Name,"01"))
    {
        printf("Error:Packet to Mp4 fail.\n");
        return -1;
    }

    return 0;
}


/*
int main(int argc, char *argv[])
{
    if (packet2Mp4("test.h264", "test.mp4"))
    {
        printf("Error:Packet to Mp4 fail.\n");
        return -1;
    }

    return 0;
}

*/