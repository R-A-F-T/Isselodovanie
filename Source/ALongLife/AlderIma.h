#pragma once

// Decoder for the one mono WAV layout emitted by Tools/prepare_audio.py.
// Fixed-size blocks, no container probing or codec work on the audio thread.
// The player's MP3s go through the platform player, never through this reader.
#include <cstdint>
#include <cstring>

namespace AlderIma
{
    constexpr int Header=60, Block=512, Frames=1017;
    inline unsigned Read32(const std::uint8_t* P)
    {
        return unsigned(P[0]) | (unsigned(P[1])<<8) | (unsigned(P[2])<<16) | (unsigned(P[3])<<24);
    }

    inline int SampleCount(const std::uint8_t* P, int Bytes)
    {
        if (!P || Bytes<=Header || Bytes>=200000 || (Bytes-Header)%Block ||
            std::memcmp(P,"RIFF",4) || std::memcmp(P+8,"WAVEfmt ",8) ||
            Read32(P+16)!=20 || Read32(P+20)!=0x00010011 || Read32(P+24)!=24000 ||
            Read32(P+32)!=0x00040200 || Read32(P+36)!=0x03f90002 ||
            std::memcmp(P+52,"data",4) || Read32(P+56)!=unsigned(Bytes-Header)) return 0;
        for(int I=Header;I<Bytes;I+=Block) if(P[I+2]>88) return 0;
        return (Bytes-Header)/Block*Frames;
    }

    inline bool Decode(const std::uint8_t* P, int Bytes, std::int16_t* Out, int Count)
    {
        if (!Out || Count<=0 || Count!=SampleCount(P,Bytes)) return false;
        constexpr int Steps[]={
            7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,
            88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,
            598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,
            3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,
            12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767
        };
        constexpr int Delta[]={-1,-1,-1,-1,2,4,6,8};
        for(int Offset=Header; Offset<Bytes; Offset+=Block){
            const auto* B=P+Offset;
            int Predictor=std::int16_t(B[0]|(B[1]<<8)), Index=B[2];
            *Out++=std::int16_t(Predictor);
            for (int I=4; I<Block; ++I) for (int Shift=0; Shift<=4; Shift+=4) {
                const int Code=(B[I]>>Shift)&15;
                const int Difference=((2*(Code&7)+1)*Steps[Index])>>3;
                Predictor+=(Code&8)?-Difference:Difference;
                Predictor=Predictor>32767?32767:Predictor< -32768?-32768:Predictor;
                Index+=Delta[Code&7];
                Index=Index>88?88:Index<0?0:Index;
                *Out++=std::int16_t(Predictor);
            }
        }
        return true;
    }
}
