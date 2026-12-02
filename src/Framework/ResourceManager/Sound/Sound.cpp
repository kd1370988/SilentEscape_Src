#include "Sound.h"

#define DR_WAV_IMPLEMENTATION
#include <dr_wav.h>

#define DR_MP3_IMPLEMENTATION
#include <dr_mp3.h>

#include <stb_vorbis.c>

bool Sound::LoadSound(const std::filesystem::path& filepath)
{
	auto ext = filepath.extension().string();

	std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

	if (ext == ".wav")
	{
		return LoadWAV(filepath);
	}
	else if (ext == ".mp3")
	{
		return LoadMP3(filepath);
	}
	else if (ext == ".ogg")
	{
		return LoadOGG(filepath);
	}

	assert(false && "Unsupported file format");
	return false;
}

bool Sound::LoadWAV(const std::filesystem::path& filepath)
{
	drwav wav;

	// ファイルを開いて解析
	if (!drwav_init_file(&wav, filepath.string().c_str(), nullptr))
	{
		return false;
	}

	// 波形データのメモリを確保
	size_t totalSampleCount = wav.totalPCMFrameCount * wav.channels;
	m_audioData.resize(totalSampleCount * sizeof(int16_t));

	// 16bitのPCMデータとして読み込む
	drwav_read_pcm_frames_s16(&wav, wav.totalPCMFrameCount, reinterpret_cast<int16_t*>(m_audioData.data()));

	// ステレオ音源を強制的にモノラルにダウンミックスする
	if (wav.channels == 2)
	{
		std::vector<uint8_t> monoData(wav.totalPCMFrameCount * sizeof(int16_t));

		int16_t* pStereo = reinterpret_cast<int16_t*>(m_audioData.data());
		int16_t* pMono = reinterpret_cast<int16_t*>(monoData.data());

		for (size_t i = 0; i < wav.totalPCMFrameCount; ++i)
		{
			int32_t mixed = (pStereo[i * 2] + pStereo[i * 2 + 1]) / 2;
			pMono[i] = static_cast<int16_t>(mixed);
		}

		m_audioData = std::move(monoData);
		wav.channels = 1;
	}

	// フォーマット情報を作成
	m_wfx.wFormatTag		= WAVE_FORMAT_PCM;
	m_wfx.nChannels			= wav.channels;
	m_wfx.nSamplesPerSec	= wav.sampleRate;
	m_wfx.wBitsPerSample	= 16;
	m_wfx.nBlockAlign		= (m_wfx.nChannels * m_wfx.wBitsPerSample) / 8;
	m_wfx.nAvgBytesPerSec	= m_wfx.nSamplesPerSec * m_wfx.nBlockAlign;
	m_wfx.cbSize			= 0;

	// 閉じる
	drwav_uninit(&wav);

	return true;
}

bool Sound::LoadMP3(const std::filesystem::path& filepath)
{
	drmp3 mp3;
	if (!drmp3_init_file(&mp3, filepath.string().c_str(), nullptr))
	{
		return false;
	}

	// フォーマット情報を作成
	m_wfx.wFormatTag = WAVE_FORMAT_PCM;
	m_wfx.nChannels = mp3.channels;
	m_wfx.nSamplesPerSec = mp3.sampleRate;
	m_wfx.wBitsPerSample = 16;
	m_wfx.nBlockAlign = (m_wfx.nChannels * m_wfx.wBitsPerSample) / 8;
	m_wfx.nAvgBytesPerSec = m_wfx.nSamplesPerSec * m_wfx.nBlockAlign;
	m_wfx.cbSize = 0;

	// 波形データのメモリを確保
	drmp3_uint64 frameCount = drmp3_get_pcm_frame_count(&mp3);
	size_t totalSampleCount = frameCount * mp3.channels;
	m_audioData.resize(totalSampleCount * sizeof(int16_t));

	// 16bitのPCMデータとして読み込む
	drmp3_read_pcm_frames_s16(&mp3, frameCount, reinterpret_cast<int16_t*>(m_audioData.data()));

	// 閉じる
	drmp3_uninit(&mp3);

	return true;
}

bool Sound::LoadOGG(const std::filesystem::path& filepath)
{
	int channels, sampleRate;
	short* decodedData = nullptr;
	// 16bitPCMにデコード
	int totalSamplesPerChannel = stb_vorbis_decode_filename(filepath.string().c_str(), &channels, &sampleRate, &decodedData);

	if (totalSamplesPerChannel < 0)
	{
		return false;	// 読み込み失敗
	}

	// フォーマット情報を作成
	m_wfx.wFormatTag		= WAVE_FORMAT_PCM;
	m_wfx.nChannels			= channels;
	m_wfx.nSamplesPerSec	= sampleRate;
	m_wfx.wBitsPerSample	= 16;
	m_wfx.nBlockAlign		= (channels * 16) / 8;
	m_wfx.nAvgBytesPerSec	= sampleRate * m_wfx.nBlockAlign;
	m_wfx.cbSize			= 0;

	// vecteo にコピー
	size_t totalBytes = totalSamplesPerChannel * channels * sizeof(short);
	m_audioData.assign(reinterpret_cast<uint8_t*>(decodedData), reinterpret_cast<uint8_t*>(decodedData) + totalBytes);

	// std_vordis_decode_filename で確保されたメモリを解放
	free(decodedData);

	return true;
}
