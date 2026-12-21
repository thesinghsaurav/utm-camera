STDMETHODIMP GetItem(REFGUID guidKey, PROPVARIANT *pValue) override {
  return attrs->GetItem(guidKey, pValue);
}
STDMETHODIMP GetItemType(REFGUID guidKey, MF_ATTRIBUTE_TYPE *pType) override {
  return attrs->GetItemType(guidKey, pType);
}
STDMETHODIMP CompareItem(REFGUID guidKey, REFPROPVARIANT Value,
                         WINBOOL *pbResult) override {
  return attrs->CompareItem(guidKey, Value, pbResult);
}
STDMETHODIMP Compare(IMFAttributes *pTheirs, MF_ATTRIBUTES_MATCH_TYPE MatchType,
                     WINBOOL *pbResult) override {
  return attrs->Compare(pTheirs, MatchType, pbResult);
}
STDMETHODIMP GetUINT32(REFGUID guidKey, UINT32 *punValue) override {
  return attrs->GetUINT32(guidKey, punValue);
}
STDMETHODIMP GetUINT64(REFGUID guidKey, UINT64 *punValue) override {
  return attrs->GetUINT64(guidKey, punValue);
}
STDMETHODIMP GetDouble(REFGUID guidKey, double *pfValue) override {
  return attrs->GetDouble(guidKey, pfValue);
}
STDMETHODIMP GetGUID(REFGUID guidKey, GUID *pguidValue) override {
  return attrs->GetGUID(guidKey, pguidValue);
}
STDMETHODIMP GetStringLength(REFGUID guidKey, UINT32 *pcchLength) override {
  return attrs->GetStringLength(guidKey, pcchLength);
}
STDMETHODIMP GetString(REFGUID guidKey, LPWSTR pwszValue, UINT32 cchBufSize,
                       UINT32 *pcchLength) override {
  return attrs->GetString(guidKey, pwszValue, cchBufSize, pcchLength);
}
STDMETHODIMP GetAllocatedString(REFGUID guidKey, LPWSTR *ppwszValue,
                                UINT32 *pcchLength) override {
  return attrs->GetAllocatedString(guidKey, ppwszValue, pcchLength);
}
STDMETHODIMP GetBlobSize(REFGUID guidKey, UINT32 *pcbBlobSize) override {
  return attrs->GetBlobSize(guidKey, pcbBlobSize);
}
STDMETHODIMP GetBlob(REFGUID guidKey, UINT8 *pBuf, UINT32 cbBufSize,
                     UINT32 *pcbBlobSize) override {
  return attrs->GetBlob(guidKey, pBuf, cbBufSize, pcbBlobSize);
}
STDMETHODIMP GetAllocatedBlob(REFGUID guidKey, UINT8 **ppBuf,
                              UINT32 *pcbSize) override {
  return attrs->GetAllocatedBlob(guidKey, ppBuf, pcbSize);
}
STDMETHODIMP GetUnknown(REFGUID guidKey, REFIID riid, LPVOID *ppv) override {
  return attrs->GetUnknown(guidKey, riid, ppv);
}
STDMETHODIMP SetItem(REFGUID guidKey, REFPROPVARIANT Value) override {
  return attrs->SetItem(guidKey, Value);
}
STDMETHODIMP DeleteItem(REFGUID guidKey) override {
  return attrs->DeleteItem(guidKey);
}
STDMETHODIMP DeleteAllItems() override { return attrs->DeleteAllItems(); }
STDMETHODIMP SetUINT32(REFGUID guidKey, UINT32 unValue) override {
  return attrs->SetUINT32(guidKey, unValue);
}
STDMETHODIMP SetUINT64(REFGUID guidKey, UINT64 unValue) override {
  return attrs->SetUINT64(guidKey, unValue);
}
STDMETHODIMP SetDouble(REFGUID guidKey, double fValue) override {
  return attrs->SetDouble(guidKey, fValue);
}
STDMETHODIMP SetGUID(REFGUID guidKey, REFGUID guidValue) override {
  return attrs->SetGUID(guidKey, guidValue);
}
STDMETHODIMP SetString(REFGUID guidKey, LPCWSTR wszValue) override {
  return attrs->SetString(guidKey, wszValue);
}
STDMETHODIMP SetBlob(REFGUID guidKey, const UINT8 *pBuf,
                     UINT32 cbBufSize) override {
  return attrs->SetBlob(guidKey, pBuf, cbBufSize);
}
STDMETHODIMP SetUnknown(REFGUID guidKey, IUnknown *pUnknown) override {
  return attrs->SetUnknown(guidKey, pUnknown);
}
STDMETHODIMP LockStore() override { return attrs->LockStore(); }
STDMETHODIMP UnlockStore() override { return attrs->UnlockStore(); }
STDMETHODIMP GetCount(UINT32 *pcItems) override {
  return attrs->GetCount(pcItems);
}
STDMETHODIMP GetItemByIndex(UINT32 unIndex, GUID *pguidKey,
                            PROPVARIANT *pValue) override {
  return attrs->GetItemByIndex(unIndex, pguidKey, pValue);
}
STDMETHODIMP CopyAllItems(IMFAttributes *pDest) override {
  return attrs->CopyAllItems(pDest);
}
