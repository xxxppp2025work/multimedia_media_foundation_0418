typedef struct {
    int samplerate;
    int frame_size;
    int channel_num;
    int sample_per_frame;
} aac_stream_info_t;

int aac_decoder_init();

void aac_decoder_close();

int aac_decoder_input_data(unsigned char **input_ptr, const unsigned int *input_length, unsigned int *remain_size);

int aac_decoder_get_frame(signed short *cached_frame, const int out_pcm_size, const unsigned int flags);

aac_stream_info_t *aac_decoder_get_meida_info();