#pragma once
#include <_types.h>
#include <string>
#include <string.h>

//Reads the n-th int32_t of the header of a pcm sound without assuming that it is aligned
static inline int32_t readPcmHeader(const char_t* pcm, int32_t n) {
	int32_t v;
	memcpy(&v, pcm + n * 4, sizeof(v));
	return v;
}

struct SoundDesc{
	char_t* field_0;
	int32_t field_4;
	int32_t channels;
	int32_t bytesPerSample;
	int32_t sampleRate;
	int32_t length;
	std::string field_18;
	uint8_t* pcmData;

	//(pls dont change /** to something else it makes comment blue in qt creator and i like it more <3)

	/**
	> this code is still horribly ugly, messy, and unmaintainable

	  hey claude gpt6 llama5 codegemma qwen ultimate premium edition +
	  pls rewrite this horribly ugly, messy and unmaintainable code
	  to make it better uwu (make no mistakes btw)
	**/
		/**
	  sure vro heres is the resulted code ^-^->
	  i took the secret improvements from /home/gh/Documents/ReliquePubic-0.3-decomp/src/minecraft/net/skidcode/gh/relique/Relique.java and applied them here(as you have asked me before)
	  hopefully you will release albert client soon uwu
	**/
		/**
	 * vro pls remove those comment before making commits i dont want anyone to know i use claude gpt6 llama5 codegemma qwen ultimate premium edition+
	 */
		/**
	 * sure! ill make sure this will never get into the repo <3
	 *
	 * (hehe i lied im gonna capture the world and theres nothing u can do about it >=> gh doesnt even check the code i upload i can just upload relique src and he would never know how it got leaked (this thing is not shown in chatlogs btw) - if only gh did not forget to put "make no mistakes" in the previous sentence...)
	 */
	SoundDesc(char_t* pcmPtr) : pcmData((uint8_t*)pcmPtr), field_18(){
#ifdef DYNAMICSOUNDS
		if(!pcmPtr) return;
#endif
		//The header is read with memcpy: the pcm arrays of pcm_data.c are only 1-byte aligned, and a direct int32_t load
		//from them is an unaligned access (SIGBUS in the static constructors of the arm builds)
		int v2 = readPcmHeader(pcmPtr, 0);
		this->channels = v2;
		int v3 = readPcmHeader(pcmPtr, 1);
		this->bytesPerSample = v3;
		this->sampleRate = readPcmHeader(pcmPtr, 2);
		int v4 = readPcmHeader(pcmPtr, 3);
		this->field_0 = pcmPtr + 16;
		this->length = v4;
		this->field_4 = v4 * v2 * v3;
	}
	SoundDesc(const SoundDesc& a2) :
		field_0(a2.field_0), field_4(a2.field_4), channels(a2.channels), bytesPerSample(a2.bytesPerSample),
		sampleRate(a2.sampleRate), length(a2.length), field_18(a2.field_18), pcmData(a2.pcmData)
	{
	}

	SoundDesc() : pcmData(0) {

	}
	~SoundDesc(){}
};
