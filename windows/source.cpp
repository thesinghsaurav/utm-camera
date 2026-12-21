#include "common.h"
#include <algorithm>
#include <ks.h>
#include <ksproxy.h>
const GUID sid = {
    0x11bd5120, 0xd124, 0x446b, {0x88, 0xe6, 0x17, 6, 2, 0x57, 0xff, 0xf9}};
const GUID category = {
    0x2939e7b8, 0xa62e, 0x4579, {0xb6, 0x74, 0xd4, 7, 0x3d, 0xfa, 0xbb, 0xba}};
const GUID share = {0x1CB378E9,
                    0xB279,
                    0x41D4,
                    {0xAF, 0x97, 0x34, 0xA2, 0x43, 0xE6, 0x83, 0x20}};
const GUID color = {
    0x17145FD1, 0x1B2B, 0x423C, {0x80, 1, 0x2B, 0x68, 0x33, 0xED, 0x35, 0x88}};
const GUID capture = {
    0xfb6c4281, 0x0353, 0x11d1, {0x90, 0x5f, 0, 0, 0xc0, 0xcc, 0x16, 0xba}};
struct __declspec(uuid("C5BC37D6-75C7-46A1-A132-81B5F723C20F")) Stream2
    : IMFMediaStream {
  virtual HRESULT STDMETHODCALLTYPE SetStreamState(int) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetStreamState(int *) = 0;
};
struct __declspec(uuid("DA62B958-3A38-4A97-BD27-149C640C0771")) Alloc
    : IUnknown {
  virtual HRESULT STDMETHODCALLTYPE SetDefaultAllocator(DWORD, IUnknown *) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetAllocatorUsage(DWORD, DWORD *,
                                                      int *) = 0;
};
#include "ids.inc"
#define REFCOUNT                                                               \
  LONG refs = 1;                                                               \
  STDMETHODIMP_(ULONG) AddRef() override {                                     \
    return InterlockedIncrement(&refs);                                        \
  }                                                                            \
  STDMETHODIMP_(ULONG) Release() override {                                    \
    LONG r = InterlockedDecrement(&refs);                                      \
    if (!r)                                                                    \
      delete this;                                                             \
    return r;                                                                  \
  }
#define QI(T)                                                                  \
  if (iid == __uuidof(T)) {                                                    \
    *pp = static_cast<T *>(this);                                              \
    AddRef();                                                                  \
    return S_OK;                                                               \
  }
#define EV                                                                     \
  ComPtr<IMFMediaEventQueue> eq;                                               \
  STDMETHODIMP GetEvent(DWORD f, IMFMediaEvent **e) override {                 \
    return eq->GetEvent(f, e);                                                 \
  }                                                                            \
  STDMETHODIMP BeginGetEvent(IMFAsyncCallback *c, IUnknown *s) override {      \
    return eq->BeginGetEvent(c, s);                                            \
  }                                                                            \
  STDMETHODIMP EndGetEvent(IMFAsyncResult *r, IMFMediaEvent **e) override {    \
    return eq->EndGetEvent(r, e);                                              \
  }                                                                            \
  STDMETHODIMP QueueEvent(MediaEventType t, REFGUID g, HRESULT h,              \
                          const PROPVARIANT *v) override {                     \
    return eq->QueueEventParamVar(t, g, h, v);                                 \
  }
class Stream final : public Stream2 {
public:
  REFCOUNT EV ComPtr<IMFMediaSource> parent;
  ComPtr<IMFStreamDescriptor> desc;
  ComPtr<IMFAttributes> attr;
  int state = 0;
  LONGLONG last = 0;
  HANDLE mapping = nullptr;
  Shared *mem = nullptr;
  ~Stream() {
    if (mem)
      UnmapViewOfFile(mem);
    if (mapping)
      CloseHandle(mapping);
  }
  STDMETHODIMP QueryInterface(REFIID iid, void **pp) override {
    *pp = nullptr;
    QI(IUnknown)
    QI(IMFMediaEventGenerator) QI(IMFMediaStream)
        QI(Stream2) return E_NOINTERFACE;
  }
  STDMETHODIMP GetMediaSource(IMFMediaSource **p) override {
    return parent.CopyTo(p);
  }
  STDMETHODIMP GetStreamDescriptor(IMFStreamDescriptor **p) override {
    return desc.CopyTo(p);
  }
  STDMETHODIMP SetStreamState(int s) override {
    state = s;
    return S_OK;
  }
  STDMETHODIMP GetStreamState(int *p) override {
    *p = state;
    return S_OK;
  }
  HRESULT init() {
    OK(MFCreateEventQueue(&eq));
    OK(MFCreateAttributes(&attr, 5));
    attr->SetUINT32(sid, 0);
    attr->SetGUID(category, capture);
    attr->SetUINT32(share, TRUE);
    attr->SetUINT32(color, 1);
    ComPtr<IMFMediaType> t;
    OK(MFCreateMediaType(&t));
    t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    t->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);
    MFSetAttributeSize(t.Get(), MF_MT_FRAME_SIZE, W, H);
    MFSetAttributeRatio(t.Get(), MF_MT_FRAME_RATE, 20, 1);
    MFSetAttributeRatio(t.Get(), MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
    t->SetUINT32(MF_MT_DEFAULT_STRIDE, W);
    t->SetUINT32(MF_MT_SAMPLE_SIZE, N);
    t->SetUINT32(MF_MT_FIXED_SIZE_SAMPLES, 1);
    t->SetUINT32(MF_MT_ALL_SAMPLES_INDEPENDENT, 1);
    t->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
    IMFMediaType *ts[] = {t.Get()};
    OK(MFCreateStreamDescriptor(0, 1, ts, &desc));
    attr->CopyAllItems(desc.Get());
    ComPtr<IMFMediaTypeHandler> h;
    OK(desc->GetMediaTypeHandler(&h));
    return h->SetCurrentMediaType(t.Get());
  }
  STDMETHODIMP RequestSample(IUnknown *token) override {
    LONGLONG now = MFGetSystemTime();
    if (last && now < last + 500000)
      Sleep((DWORD)std::min<LONGLONG>(50, (last + 500000 - now) / 10000));
    last = MFGetSystemTime();
    ComPtr<IMFSample> s;
    ComPtr<IMFMediaBuffer> b;
    OK(MFCreateSample(&s));
    OK(MFCreateMemoryBuffer(N, &b));
    BYTE *p;
    OK(b->Lock(&p, nullptr, nullptr));
    if (!mem) {
      mapping = OpenFileMappingW(FILE_MAP_READ, FALSE, mapname);
      if (mapping)
        mem = (Shared *)MapViewOfFile(mapping, FILE_MAP_READ, 0, 0,
                                      sizeof(Shared));
    }
    if (mem && GetTickCount64() - mem->tick < 1200) {
      LONG idx = mem->index;
      MemoryBarrier();
      memcpy(p, mem->frames[idx & 1], N);
    } else {
      memset(p, 16, W * H);
      memset(p + W * H, 128, N - W * H);
    }
    b->Unlock();
    b->SetCurrentLength(N);
    s->AddBuffer(b.Get());
    s->SetSampleTime(last);
    s->SetSampleDuration(500000);
    if (token)
      s->SetUnknown(MFSampleExtension_Token, token);
    return eq->QueueEventParamUnk(MEMediaSample, GUID_NULL, S_OK, s.Get());
  }
};
class Source final : public IMFMediaSourceEx, public Alloc, public IKsControl {
public:
  REFCOUNT EV ComPtr<Stream> stream;
  ComPtr<IMFAttributes> attrs;
  ComPtr<IMFPresentationDescriptor> pd;
  bool first = true;
  STDMETHODIMP QueryInterface(REFIID iid, void **pp) override {
    *pp = nullptr;
    if (iid == IID_IUnknown) {
      *pp = static_cast<IMFMediaSource *>(this);
      AddRef();
      return S_OK;
    }
    QI(IMFMediaSourceEx)
    QI(IMFMediaSource) QI(IMFMediaEventGenerator) QI(Alloc)
        QI(IKsControl) return E_NOINTERFACE;
  }
  STDMETHODIMP KsProperty(PKSPROPERTY, ULONG, LPVOID, ULONG, ULONG *) override {
    return HRESULT_FROM_WIN32(ERROR_SET_NOT_FOUND);
  }
  STDMETHODIMP KsMethod(PKSMETHOD, ULONG, LPVOID, ULONG, ULONG *) override {
    return HRESULT_FROM_WIN32(ERROR_SET_NOT_FOUND);
  }
  STDMETHODIMP KsEvent(PKSEVENT, ULONG, LPVOID, ULONG, ULONG *) override {
    return HRESULT_FROM_WIN32(ERROR_SET_NOT_FOUND);
  }
  STDMETHODIMP SetDefaultAllocator(DWORD, IUnknown *) override { return S_OK; }
  STDMETHODIMP GetAllocatorUsage(DWORD id, DWORD *in, int *use) override {
    *in = id;
    *use = 1;
    return S_OK;
  }
  HRESULT init(IMFAttributes *a) {
    OK(MFCreateEventQueue(&eq));
    OK(MFCreateAttributes(&attrs, 10));
    a->CopyAllItems(attrs.Get());
    attrs->SetGUID(MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE,
                   MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_GUID);
    stream.Attach(new Stream);
    OK(stream->init());
    auto d = stream->desc.Get();
    OK(MFCreatePresentationDescriptor(1, &d, &pd));
    pd->SelectStream(0);
    stream->parent = static_cast<IMFMediaSource *>(this);
    return S_OK;
  }
  STDMETHODIMP GetCharacteristics(DWORD *p) override {
    *p = MFMEDIASOURCE_IS_LIVE;
    return S_OK;
  }
  STDMETHODIMP
  CreatePresentationDescriptor(IMFPresentationDescriptor **p) override {
    return pd->Clone(p);
  }
  STDMETHODIMP Start(IMFPresentationDescriptor *, const GUID *,
                     const PROPVARIANT *) override {
    if (!stream)
      return MF_E_SHUTDOWN;
    PROPVARIANT v = {};
    v.vt = VT_I8;
    v.hVal.QuadPart = MFGetSystemTime();
    stream->state = 2;
    OK(eq->QueueEventParamUnk(first ? MENewStream : MEUpdatedStream, GUID_NULL,
                              S_OK, stream.Get()));
    first = false;
    OK(stream->QueueEvent(MEStreamStarted, GUID_NULL, S_OK, &v));
    return QueueEvent(MESourceStarted, GUID_NULL, S_OK, &v);
  }
  STDMETHODIMP Stop() override {
    if (!stream)
      return MF_E_SHUTDOWN;
    stream->state = 0;
    stream->QueueEvent(MEStreamStopped, GUID_NULL, S_OK, nullptr);
    return QueueEvent(MESourceStopped, GUID_NULL, S_OK, nullptr);
  }
  STDMETHODIMP Pause() override { return MF_E_INVALID_STATE_TRANSITION; }
  STDMETHODIMP Shutdown() override {
    if (stream) {
      stream->eq->Shutdown();
      stream->parent.Reset();
      stream.Reset();
    }
    return eq->Shutdown();
  }
  STDMETHODIMP GetSourceAttributes(IMFAttributes **p) override {
    return attrs.CopyTo(p);
  }
  STDMETHODIMP GetStreamAttributes(DWORD, IMFAttributes **p) override {
    return stream ? stream->attr.CopyTo(p) : MF_E_SHUTDOWN;
  }
  STDMETHODIMP SetD3DManager(IUnknown *) override { return S_OK; }
};
struct Activation final : IMFActivate {
  REFCOUNT
  ComPtr<IMFAttributes> attrs;
  Activation() { MFCreateAttributes(&attrs, 20); }
  STDMETHODIMP QueryInterface(REFIID iid, void **pp) override {
    *pp = nullptr;
    QI(IUnknown) QI(IMFActivate) QI(IMFAttributes) return E_NOINTERFACE;
  }
#include "attr.inc"
  STDMETHODIMP ActivateObject(REFIID iid, void **pp) override {
    ComPtr<Source> s;
    s.Attach(new Source);
    OK(s->init(attrs.Get()));
    return s->QueryInterface(iid, pp);
  }
  STDMETHODIMP ShutdownObject() override { return S_OK; }
  STDMETHODIMP DetachObject() override { return S_OK; }
};
struct Factory final : IClassFactory {
  REFCOUNT
  STDMETHODIMP QueryInterface(REFIID iid, void **pp) override {
    *pp = nullptr;
    QI(IUnknown) QI(IClassFactory) return E_NOINTERFACE;
  }
  STDMETHODIMP LockServer(BOOL) override { return S_OK; }
  STDMETHODIMP CreateInstance(IUnknown *outer, REFIID iid, void **pp) override {
    if (outer)
      return CLASS_E_NOAGGREGATION;
    ComPtr<Activation> a;
    a.Attach(new Activation);
    return a->QueryInterface(iid, pp);
  }
};
extern "C" __declspec(dllexport) HRESULT WINAPI DllGetClassObject(REFCLSID id,
                                                                  REFIID iid,
                                                                  void **pp) {
  GUID g;
  CLSIDFromString(cls, &g);
  if (id != g)
    return CLASS_E_CLASSNOTAVAILABLE;
  ComPtr<Factory> f;
  f.Attach(new Factory);
  return f->QueryInterface(iid, pp);
}
extern "C" __declspec(dllexport) HRESULT WINAPI DllCanUnloadNow() {
  return S_FALSE;
}
