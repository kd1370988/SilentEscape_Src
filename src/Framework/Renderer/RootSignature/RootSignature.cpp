#include "RootSignature.h"
#include "RootSignatureDesc/RootSignatureDesc.h"

Engine::RootSignature::RootSignature::~RootSignature()
{
    Term();
}

bool Engine::RootSignature::RootSignature::Init(ID3D12Device* device, const RootSignatureDesc& desc)
{
    if (!device)return false;

    // 念のため解放
    Term();

    // シリアライズ
    ComPtr<ID3DBlob> signatureBlob;
    ComPtr<ID3DBlob> errorBlob;

    auto hr = D3D12SerializeRootSignature(
        &desc.GetDesc(),
        D3D_ROOT_SIGNATURE_VERSION_1,
        signatureBlob.GetAddressOf(),
        errorBlob.GetAddressOf());

    if (FAILED(hr))
    {
#ifdef _DEBUG
        if (errorBlob)
        {
            OutputDebugStringA(
                (char*)errorBlob->GetBufferPointer());
        }
#endif
        return false;
    }

    hr = device->CreateRootSignature(
        0,
        signatureBlob->GetBufferPointer(),
        signatureBlob->GetBufferSize(),
        IID_PPV_ARGS(m_rootSig.GetAddressOf()));
    if (FAILED(hr))
    {
        return false;
    }

    return true;
}

void Engine::RootSignature::RootSignature::Term()
{
    m_rootSig.Reset();
}

ID3D12RootSignature* Engine::RootSignature::RootSignature::Get() const
{
    return m_rootSig.Get();
}
