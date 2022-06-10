# HiStreamer<a name="EN-US_TOPIC_0000001148809513"></a>

- [HiStreamer<a name="EN-US_TOPIC_0000001148809513"></a>](#histreamer)
  - [Introduction<a name="section1158716411637"></a>](#introduction)
  - Logical architecture
  - List of plug-ins
  - Directory Structure
  - Repositories Involved

## Introduction<a name="section1158716411637"></a>

HiStreamer is the foundation module of the multimedia subsystem. It provides a processing pipeline and plug-ins required by the media framework, such as the file source, codecs, muxer and demuxer, and audio and video data processor.

## Logical architecture
As a media engine, HiStreamer connects to media_Standard (on a Standard device) or Media_Lite (on a Mini or Small device) and provides application apis externally. It is divided into three layers:
- Application scenario Encapsulation layer: for example, HiPlayer and HiRecorder.
- Pipeline framework layer: including Pipeline framework, each Filter node implementation.
- Plug-in layer: includes plug-in framework, various plug-ins.

![Logical architecture diagram](images/histreamer_architecture.png)

## Plugin list
The HiStreamer plug-in list is as follows:
| The plug-in name   | path      |External dependencies | License  | function         | applicable scene |
| --         | --          | --  | --       | --           | --          |
| FFMPEG Adapter| plugins/ffmpeg_adapter | FFMPEG | LGPL etc. | de-encapsulation:mp3,m4a,mp4,wav<br>decode :mp3,aac | < BR > Small/Standard devices that support dynamic linking |
| File Source | plugins/source/file_source | FileSystem | Apache | Reading file data | All the equipment |
| Minimp3 Adapter | plugins/minimp3_adapter | minimp3 | CC0 | de-encapsulation: mp3<br>decode : mp3 | All the equipment |
| Minimp4 Demuxer | plugins/demuxer/minimp4_demuxer | minimp4 | CC0 | de-encapsulation: m4a | All the equipment |
| Aac Demuxer | plugins/demuxer/aac_demuxer | NA | Apache | de-encapsulation: aac | All the equipment |
| HDI Sink | plugins/hdi_adapter | Audio HDI | Apache | play music  | mini/small equipment|



## Directory Structure

The structure of the repository directory is as follows:

```
/foundation/multimedia/histreamer      # HiStreamer media engine component business code
├─LICENSE                              # The license file
├─engine                               # The engine code
│  ├─foundation                        # Basic tool classes, including OS adaptation
│  ├─pipeline                          # pipeline frame
│  │  ├─core                           # pipeline core implementation
│  │  ├─factory                        # filter factory
│  │  └─filters                        # Several filter node implementations
│  │      ├─codec                      # Codec node implementation
│  │      ├─demux                      # Decapsulation node implementation
│  │      ├─sink                       # Output node implementation
│  │      └─source                     # Data source node implementation
│  ├─player                            # Player package
│  └─plugin                            # plug-in
│     ├─common                         # The underlying type definitions on which the plug-in interface depends
│     ├─core                           # Plug-in Framework
│     ├─interface                      # Plug-in interface
│     └─plugins                        # Several plug-in implementations
│         ├─minimp3_adapter            # minimp3 adapter
│         ├─ffmpeg_adapter             # FFMPEG adaption (adaption into encapsulation and decapsulation, codec plug-in)
│         ├─hdi_adapter                # HDI adaptor (adaptor to output plug-in)
│         ├─demuxer                    # Unpack the plug-in
│         ├─sink                       # Output plug-in
│         └─source                     # Data source plug-in
└─interface                            # Engine external interface
```

## Repositories Involved

- [multimedia Subsystem](https://gitee.com/openharmony/docs/blob/master/en/readme/multimedia.md)

- [media_standard](https://gitee.com/openharmony/multimedia_media_standard)

- [media_lite](https://gitee.com/openharmony/multimedia_media_lite)

- **multimedia_histreamer**