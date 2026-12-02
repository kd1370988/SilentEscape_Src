struct AudioSourceData
{
    float3  Position;
    float   Volume;
    
    float3  Direction;
    float   CosConeAngle;
};

struct AudioRayResult
{
    float3  HitPosition[8]; // 最大反射回数
    float   HitVolume[8]; // 到達時の音量
    
    float   HitDistance;
    float3  HitNormal;
    uint    IsHit;
};

struct HearingTargetData
{
    float3 Position;
    float HearingRadius;
};

struct HearingSound
{
    uint    SourceIndex;
    float   PerceivedVolume;
    
    float3  SoundPos;
    float3  HeardPos;
    
    uint    PathCount;
    float3  SoundPath[8];
};

struct HearingResult
{
    uint         HeardCount;
    HearingSound Sounds[2];
};

cbuffer HearingConstants : register(b0)
{
    uint SourceCount;
    uint ListenerCount;
    uint RaysPerSource;
    uint MaxTraceNum;
};

cbuffer RootConstants : register(b1)
{
    uint g_AudioRayResultBufferIdx;
    uint g_AudioSourceBufferIdx;
    uint g_HearingTargetBufferIdx;
    uint g_HearingResultBufferIdx;
};

float DistancePointToSegment
(
    float3 pos,
    float3 start,
    float3 end,
    out float3 closestPos 
)
{
    float3 segment = end - start;
    
    float lengthSq = dot(segment, segment);
    
    if (lengthSq <= 0.001f)
    {
        closestPos = start;
        return distance(pos, start);
    }
    
    float t = dot(pos - start, segment) / lengthSq;
    t = clamp(t, 0.0f, 1.0f);
    
    closestPos = start + segment * t;
    
    return distance(pos, closestPos);
}

[numthreads(64, 1, 1)]
void main(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    uint listenerIdx = dispatchThreadID.x;
    
    if (listenerIdx >= ListenerCount)
    {
        return;
    }
    
    StructuredBuffer<AudioSourceData>   audioSources    = ResourceDescriptorHeap[g_AudioSourceBufferIdx];
    StructuredBuffer<AudioRayResult>    audioRayResults = ResourceDescriptorHeap[g_AudioRayResultBufferIdx];
    StructuredBuffer<HearingTargetData> listeners       = ResourceDescriptorHeap[g_HearingTargetBufferIdx];

    HearingTargetData listener = listeners[listenerIdx];
    
    HearingResult result;
    result.HeardCount = 0;
    
    // 上位２つを初期化
    [unroll]
    for (uint i = 0; i < 2; ++i)
    {
        result.Sounds[i].SourceIndex = 0;
        result.Sounds[i].PerceivedVolume = 0.0f;
        result.Sounds[i].SoundPos = float3(0, 0, 0);
        result.Sounds[i].HeardPos = float3(0, 0, 0);
        result.Sounds[i].PathCount = 0;

        [unroll]
        for (uint j = 0; j < 8; ++j)
        {
            result.Sounds[i].SoundPath[j] = float3(0, 0, 0);
        }
    }
    
    // 全音源を調べる
    for (uint sourceIdx = 0; sourceIdx < SourceCount;++sourceIdx)
    {
        // 経路・位置は一番強かったRayを採用
        float   strongestVolume     = 0.0f;
        float3  strongestHeardPos   = float3(0, 0, 0);
        uint    strongestPathCount  = 0;
        float3  strongestSoundPath[8];
        
        [unroll]
        for (uint j = 0; j < 8; ++j)
        {
            strongestSoundPath[j] = float3(0, 0, 0);
        }

        AudioSourceData source = audioSources[sourceIdx];
        
        // 全Rayを調べる
        for (uint rayIdx = 0; rayIdx < RaysPerSource;++rayIdx)
        {
            uint globalIndex = sourceIdx * RaysPerSource + rayIdx;
            
            AudioRayResult ray = audioRayResults[globalIndex];
            
            if(ray.IsHit == 0)
            {
                continue;
            }
            
            float3 lastPos = source.Position;
            
            float  bestVolume    = 0.0f;
            float3 bestHeardPos  = float3(0, 0, 0);
            uint   bestPathCount = 0;
            
            // 反射経路を調べる
            for (uint j = 0; j < MaxTraceNum; ++j)
            {
                float3 currentPos = ray.HitPosition[j];
                
                if (dot(currentPos, currentPos) < 0.001f)
                {
                    break;
                }
                
                float3 closestPos;
                
                float dist = DistancePointToSegment(listener.Position, lastPos, currentPos, closestPos);
                
                if(dist <= listener.HearingRadius)
                {
                    float volume = ray.HitVolume[j];
                    
                    if(volume > bestVolume)
                    {
                        bestVolume    = volume;
                        bestHeardPos  = closestPos;
                        bestPathCount = j + 1;
                    }
                }
                
                lastPos = currentPos;
            }
            
            // このRayは聞こえなかった
            if (bestVolume <= 0.0f)
            {
                continue;
            }
            
            // 経路は最も強いRayを採用
            if(bestVolume > strongestVolume)
            {
                strongestVolume     = bestVolume;
                strongestHeardPos   = bestHeardPos;
                strongestPathCount  = bestPathCount;
                
                // 音の経路をコピー
                [unroll]
                for (uint j = 0; j < 8; ++j)
                {
                   strongestSoundPath[j] = float3(0, 0, 0);

                   if (j < bestPathCount)
                   {
                       strongestSoundPath[j] = ray.HitPosition[j];
                   }
                }
            }
        }
        
        if(strongestVolume <= 0.0f)
        {
            continue;
        }
        
         // HearingSoundを作成
        HearingSound candidate;
        candidate.SourceIndex       = sourceIdx;
        candidate.PerceivedVolume   = strongestVolume;
        candidate.SoundPos          = source.Position;
        candidate.HeardPos          = strongestHeardPos;
        candidate.PathCount         = strongestPathCount;
            
        [unroll]
        for (uint k = 0; k < 8; ++k)
        {
            candidate.SoundPath[k] = strongestSoundPath[k];
        }
            
            // 上位２つに入れる
        if (result.HeardCount == 0)
        {
            result.Sounds[0] = candidate;
            result.HeardCount = 1;
        }
        else if (result.HeardCount == 1)
        {
            if (candidate.PerceivedVolume > result.Sounds[0].PerceivedVolume)
            {
                result.Sounds[1] = result.Sounds[0];
                result.Sounds[0] = candidate;
            }
            else
            {
                result.Sounds[1] = candidate;
            }
                
            result.HeardCount = 2;
        }
        else
        {
                // 1位より強い
            if (candidate.PerceivedVolume > result.Sounds[0].PerceivedVolume)
            {
                result.Sounds[1] = result.Sounds[0];
                result.Sounds[0] = candidate;
            }
                // 2位より強い
            else if (candidate.PerceivedVolume > result.Sounds[1].PerceivedVolume)
            {
                result.Sounds[1] = candidate;
            }
        }
    }
    
    RWStructuredBuffer<HearingResult> hearingResults = ResourceDescriptorHeap[g_HearingResultBufferIdx];
    hearingResults[listenerIdx] = result;
}