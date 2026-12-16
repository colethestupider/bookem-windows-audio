/* CsAudio provider side (see csaudio.h). */
#include "driver.h"

/* Argument2 marker for our own notifications, so our callback can ignore them. */
static int JsofCsAudioToken = 0x4A534F46;

static VOID
JsofCsAudioCallback(_In_opt_ PVOID CallbackContext, _In_opt_ PVOID Argument1, _In_opt_ PVOID Argument2)
{
    PJSOF_CSAUDIO cs = (PJSOF_CSAUDIO)CallbackContext;
    if (!cs || !Argument1 || Argument2 == &JsofCsAudioToken) {
        return;
    }

    CsAudioArg arg;
    RtlZeroMemory(&arg, sizeof(arg));
    const CsAudioArg* in = (const CsAudioArg*)Argument1;
    RtlCopyMemory(&arg, in, min(in->argSz, sizeof(arg)));

    if (arg.endpointRequest == CSAudioEndpointRegister) {
        switch (arg.endpointType) {
        case CSAudioEndpointTypeSpeaker:   InterlockedExchange(&cs->SpeakerRegistered, 1); break;
        case CSAudioEndpointTypeHeadphone: InterlockedExchange(&cs->HeadphoneRegistered, 1); break;
        case CSAudioEndpointTypeMicJack:   InterlockedExchange(&cs->MicJackRegistered, 1); break;
        default: break;
        }
        JSOF_LOG("CsAudio: codec registered endpoint %d", (int)arg.endpointType);
    }
}

NTSTATUS JsofCsAudioInit(_Inout_ PJSOF_CSAUDIO cs)
{
    UNICODE_STRING name;
    RtlInitUnicodeString(&name, L"\\CallBack\\CsAudioCallbackAPI");

    OBJECT_ATTRIBUTES oa;
    InitializeObjectAttributes(&oa, &name,
        OBJ_KERNEL_HANDLE | OBJ_OPENIF | OBJ_CASE_INSENSITIVE | OBJ_PERMANENT, NULL, NULL);

    NTSTATUS status = ExCreateCallback(&cs->Callback, &oa, TRUE, TRUE);
    if (!NT_SUCCESS(status)) {
        JSOF_LOG("ExCreateCallback failed 0x%x", status);
        cs->Callback = NULL;
        return status;
    }
    cs->Registration = ExRegisterCallback(cs->Callback, JsofCsAudioCallback, cs);
    if (!cs->Registration) {
        ObDereferenceObject(cs->Callback);
        cs->Callback = NULL;
        return STATUS_NO_CALLBACK_ACTIVE;
    }
    /* Ask codec drivers that are already running to (re)register their endpoints. */
    JsofCsAudioNotify(cs, CSAudioEndpointTypeDSP, CSAudioEndpointRegister);
    return STATUS_SUCCESS;
}

VOID JsofCsAudioDeinit(_Inout_ PJSOF_CSAUDIO cs)
{
    if (cs->Registration) {
        ExUnregisterCallback(cs->Registration);
        cs->Registration = NULL;
    }
    if (cs->Callback) {
        ObDereferenceObject(cs->Callback);
        cs->Callback = NULL;
    }
}

VOID JsofCsAudioNotify(_In_ PJSOF_CSAUDIO cs, _In_ CSAudioEndpointType type, _In_ CSAudioEndpointRequest request)
{
    if (!cs->Callback) {
        return;
    }
    CsAudioArg arg;
    RtlZeroMemory(&arg, sizeof(arg));
    arg.argSz = sizeof(arg);
    arg.endpointType = type;
    arg.endpointRequest = request;
    ExNotifyCallback(cs->Callback, &arg, &JsofCsAudioToken);
}

/* rt5682s only programs its PLL after it is told the SSP clocking. */
VOID JsofCsAudioSendI2S(_In_ PJSOF_CSAUDIO cs, _In_ CSAudioEndpointType type,
    _In_ UINT32 mclk, _In_ UINT32 bclk, _In_ UINT32 rate, _In_ UINT32 slots,
    _In_ UINT32 slotWidth, _In_ UINT32 rxSlots, _In_ UINT32 txSlots, _In_ UINT32 validBits)
{
    if (!cs->Callback) {
        return;
    }
    CsAudioArg arg;
    RtlZeroMemory(&arg, sizeof(arg));
    arg.argSz = sizeof(arg);
    arg.endpointType = type;
    arg.endpointRequest = CSAudioEndpointI2SParameters;
    arg.i2sParameters.version = 1;
    arg.i2sParameters.mclk = mclk;
    arg.i2sParameters.bclk_rate = bclk;
    arg.i2sParameters.frequency = rate;
    arg.i2sParameters.tdm_slots = slots;
    arg.i2sParameters.tdm_slot_width = slotWidth;
    arg.i2sParameters.rx_slots = rxSlots;
    arg.i2sParameters.tx_slots = txSlots;
    arg.i2sParameters.valid_bits = validBits;
    ExNotifyCallback(cs->Callback, &arg, &JsofCsAudioToken);
}
