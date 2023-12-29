/*
 * Copyright (c) 2022-2022 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#define HST_LOG_TAG "HlsMediaDownloader"

#include "hls_media_downloader.h"
#include "hls_playlist_downloader.h"
#include "securec.h"
#include <algorithm>
#include "plugin/common/plugin_time.h"
#include "openssl/aes.h"

namespace OHOS {
namespace Media {
namespace Plugin {
namespace HttpPlugin {
namespace {
constexpr int RING_BUFFER_SIZE = 5 * 48 * 1024;
}

// Description:
//   hls manifest, m3u8 --- content get from m3u8 url, we get play list from the content
//   fragment --- one item in play list, download media data according to the fragment address.
HlsMediaDownloader::HlsMediaDownloader() noexcept
{
    buffer_ = std::make_shared<RingBuffer>(RING_BUFFER_SIZE);
    buffer_->Init();

    downloader_ = std::make_shared<Downloader>("hlsMedia");
    downloadTask_ = std::make_shared<OSAL::Task>(std::string("FragmentDownload"));
    downloadTask_->RegisterHandler([this] { FragmentDownloadLoop(); });

    playList_ = std::make_shared<BlockingQueue<PlayInfo>>("PlayList", 50); // 50

    dataSave_ =  [this] (uint8_t*&& data, uint32_t&& len) {
        return SaveData(std::forward<decltype(data)>(data), std::forward<decltype(len)>(len));
    };

    playListDownloader_ = std::make_shared<HlsPlayListDownloader>();
    playListDownloader_->SetPlayListCallback(this);
}

void HlsMediaDownloader::FragmentDownloadLoop()
{   
    auto playInfo = playList_->Pop();
    std::string url = playInfo.url_;
    if (url.empty()) { // when monitor pause, playList_ set active false, it's empty
        OSAL::SleepFor(10); // 10
        return;
    }
    if (!fragmentDownloadStart[url]) {
        fragmentDownloadStart[url] = true;
        PutRequestIntoDownloader(playInfo, 0);
    }
}

void HlsMediaDownloader::PutRequestIntoDownloader(const PlayInfo& playInfo, int64_t startTimePos)
{
    auto realStatusCallback = [this] (DownloadStatus&& status, std::shared_ptr<Downloader>& downloader,
                                        std::shared_ptr<DownloadRequest>& request) {
        statusCallback_(status, downloader_, std::forward<decltype(request)>(request));
    };
    // TO DO: If the fragment file is too large, should not requestWholeFile.
    downloadRequest_ = std::make_shared<DownloadRequest>(playInfo.url_, playInfo.duration_, dataSave_, realStatusCallback, true);
    // push request to back queue for seek
    auto ret = std::find_if(backPlayList_.begin(), backPlayList_.end(), [&](std::shared_ptr<DownloadRequest> downloadRequest) {
        return downloadRequest->GetUrl() == downloadRequest_->GetUrl();
    });
    if (ret == backPlayList_.end()) {   
        MEDIA_LOG_I("LGK2 PutRequestIntoDownloader " PUBLIC_LOG_S, playInfo.url_.c_str());
        backPlayList_.push_back(downloadRequest_);
    }
    if (startTimePos > 0) {   
        downloadRequest_->SetIsFileSizeRequest(true);
        downloader_->Download(downloadRequest_);
    }
    downloadRequest_->SetStartTimePos(startTimePos);
    downloader_->Download(downloadRequest_); // -1
    downloader_->Start();
}

bool HlsMediaDownloader::Open(const std::string& url)
{
    playListDownloader_->Open(url);
    downloadTask_->Start();
    return true;
}

void HlsMediaDownloader::Close(bool isAsync)
{
    buffer_->SetActive(false);
    playList_->SetActive(false);
    downloadTask_->Stop();
    playListDownloader_->Close();
    downloader_->Stop();
}

void HlsMediaDownloader::Pause()
{
    bool cleanData = GetSeekable() != Seekable::SEEKABLE;
    buffer_->SetActive(false, cleanData);
    playList_->SetActive(false, cleanData);
    playListDownloader_->Pause();
    downloadTask_->Pause();
    downloader_->Pause();
}

void HlsMediaDownloader::Resume()
{
    buffer_->SetActive(true);
    playList_->SetActive(true);
    playListDownloader_->Resume();
    downloadTask_->Start();
    downloader_->Resume();
}

bool HlsMediaDownloader::Read(unsigned char* buff, unsigned int wantReadLength,
                              unsigned int& realReadLength, bool& isEos)
{
    FALSE_RETURN_V(buffer_ != nullptr, false);
    realReadLength = buffer_->ReadBuffer(buff, wantReadLength, 2); // wait 2 times
    MEDIA_LOG_D("Read: wantReadLength " PUBLIC_LOG_D32 ", realReadLength " PUBLIC_LOG_D32 ", isEos "
                PUBLIC_LOG_D32, wantReadLength, realReadLength, isEos);
    return true;
}

bool HlsMediaDownloader::SeekToTime(int64_t offset)
{   
    FALSE_RETURN_V(buffer_ != nullptr, false);
    MEDIA_LOG_I("Seek: buffer size " PUBLIC_LOG_ZU ", offset " PUBLIC_LOG_D32, buffer_->GetSize(), offset);
    if (buffer_->Seek(offset)) {
        return true;
    }
    buffer_->Clear(); // First clear buffer, avoid no available buffer then task pause never exit.
    downloader_->Cancle();
    buffer_->Clear();
    downloader_->Start();
    FindSeekRequest(offset);
    MEDIA_LOG_I("SeekToTime end\n");
    return true;
}

size_t HlsMediaDownloader::GetContentLength() const
{
    return 0;
}

int64_t HlsMediaDownloader::GetDuration() const
{   
    MEDIA_LOG_I("GetDuration " PUBLIC_LOG_D64 , playListDownloader_->GetDuration());
    return playListDownloader_->GetDuration();
}

Seekable HlsMediaDownloader::GetSeekable() const
{
    return playListDownloader_->GetSeekable();
}

void HlsMediaDownloader::SetCallback(Callback* cb)
{
    callback_ = cb;
}

void HlsMediaDownloader::OnPlayListChanged(const std::vector<PlayInfo>& playList)
{   
    for (auto& fragment : playList) {
        playList_->Push(fragment);
    }
}

bool HlsMediaDownloader::GetStartedStatus()
{
    return playListDownloader_->GetPlayListDownloadStatus() && startedPlayStatus_;
}

constexpr uint32_t DECRYPT_UNIT_LEN = 16;
static uint8_t decryptBuffer[RING_BUFFER_SIZE] {0};      // 待解码的数据(1个ts)
bool HlsMediaDownloader::SaveData(uint8_t* data, uint32_t len)
{
    startedPlayStatus_ = true;
    OnWriteRingBuffer(len);
    // 存放16字节对齐后剩余的数据, 缓存
    static uint8_t dataLeastBuffer[DECRYPT_UNIT_LEN] {0};    
    static uint32_t bufferLeast = 0;        // 对齐后剩余字节数
    int32_t writeLen = 0;                   // 从输入数据中实际解码/写入长度
    uint8_t* writeDataPoint = data;         // 当前读输入数据位置
    uint32_t waitLen = len;
    static uint64_t totalLen = 0;           // TODO: 验证用检查解码正确性
    // MEDIA_LOG_I("HlsMediaDownloader, data size " PUBLIC_LOG_U64 ".", len);

    if (key_len_ == 0) {      // 无需解码
        return buffer_->WriteBuffer(data, len);
    }
    if ((len + bufferLeast) < DECRYPT_UNIT_LEN) {     // 数据量不足以解码
        memcpy_s(dataLeastBuffer + bufferLeast, DECRYPT_UNIT_LEN - bufferLeast, data, len);
        bufferLeast += len;
        return true;
    }
    // todo 想想有没有更直观的 算数方式
    // writeLen 本次解密，输入数据可解密的部分 
    writeLen = ((waitLen + bufferLeast) / DECRYPT_UNIT_LEN) * DECRYPT_UNIT_LEN - bufferLeast;
    memcpy_s(decryptBuffer, bufferLeast, dataLeastBuffer, bufferLeast);
    memcpy_s(decryptBuffer + bufferLeast, RING_BUFFER_SIZE - bufferLeast, writeDataPoint, writeLen);
    // 解密函数，writeLen + bufferLeast 确保16的倍数 
    uint64_t decryptLen = writeLen + bufferLeast;
    DecryptWithAes128cbc(decryptBuffer, decryptLen);
    MEDIA_LOG_I("HlsMediaDownloader ,decrypted data location" PUBLIC_LOG_U64 ".", totalLen);
    totalLen += decryptLen;
    if (!buffer_->WriteBuffer(decryptBuffer, writeLen + bufferLeast)) {
        return false;
    }
    bufferLeast = 0;
    memset_s(dataLeastBuffer, DECRYPT_UNIT_LEN, 0x00, DECRYPT_UNIT_LEN);
    writeDataPoint += writeLen;
    waitLen -= writeLen;

    // 对齐残余数据保存
    if (waitLen > 0) {
        bufferLeast = waitLen;
        memcpy_s(dataLeastBuffer, DECRYPT_UNIT_LEN, writeDataPoint, waitLen);
    }
    return true;
}

void HlsMediaDownloader::SetStatusCallback(StatusCallbackFunc cb)
{
    statusCallback_ = cb;
    playListDownloader_->SetStatusCallback(cb);
}

std::vector<uint32_t> HlsMediaDownloader::GetBitRates()
{   
    return playListDownloader_->GetBitRates();
}

bool HlsMediaDownloader::SelectBitRate(uint32_t bitRate)
{   
    if (playListDownloader_->IsBitrateSame(bitRate)) {
        return 0;
    }
    buffer_->Clear(); // First clear buffer, avoid no available buffer then task pause never exit.
    downloader_->Stop();
    buffer_->Clear();
    playListDownloader_->Stop();

    // clear request queue
    playList_->SetActive(false, true);
    playList_->SetActive(true);
    fragmentDownloadStart.clear();
    backPlayList_.clear();
    
    // switch to des bitrate
    playListDownloader_->SelectBitRate(bitRate);
    downloader_->Start();
    playListDownloader_->Start();
    playListDownloader_->UpdateManifest();
    return 1;
}

void HlsMediaDownloader::OnSourceKeyChange(const uint8_t* key, size_t key_len, const uint8_t* iv)
{
    // MEDIA_LOG_I("zzh OnSourceKeyChange save key start key_len:" PUBLIC_LOG_U32, key_len);
    key_len_ = key_len;
    if(key_len == 0) {
        return;
    }
    memcpy_s(key_, 16, key, key_len);
    memcpy_s(iv_, 16, iv, 16);
    // aes解码编码协议
    AES_set_decrypt_key(key_, 128, &aes_key_);
}

// TODO: <zzh>
void HlsMediaDownloader::DecryptWithAes128cbc(uint8_t* ciphertext, size_t len)
{
    // MEDIA_LOG_I("zzh DecryptWithAes128cbc start.\n");
    // TODO: maybe aes_key should be intialized and changed in OnSourceKeyChange 优化尝试将aes_key的初始化转移
    std::unique_ptr<uint8_t[]> buff = CppExt::make_unique<uint8_t[]>(len);
    AES_cbc_encrypt(ciphertext, buff.get(), len, &aes_key_, iv_, AES_DECRYPT);
    memcpy_s(ciphertext, len, buff.get(), len);
    // uint8_t* buff = new uint8_t[len];
    // AES_cbc_encrypt(ciphertext, buff, len, &aes_key_, iv_, AES_DECRYPT);
    // memcpy_s(ciphertext, len, buff,len);
    // delete[] buff;
    // MEDIA_LOG_I("zzh DecryptWithAes128cbc end.\n");
}





}
}
}
}