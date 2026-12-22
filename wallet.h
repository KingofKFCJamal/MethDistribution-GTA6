// The wallet — ported from Kerosene's src/wallet.cpp (MIT; the payment
// method is worldsmith's, GPL-3.0-or-later). Only the wallet bucket is
// kept: read the carried cash, add to it, or set it to a value. The guards,
// byte-signature checks and HUD bookkeeping are Kerosene's, unchanged.
// ============================================================================
namespace wallet {

enum class Result { Ok, Unsupported, NoPlayer, NotReady, NoCashItem, Invalid, AtLimit, Faulted, NoOwnWallet, Refused, Unconfirmed };

const char* text(Result r) {
    switch (r) {
        case Result::Ok:          return "ok";
        case Result::Unsupported: return "not available on this game build";
        case Result::NoPlayer:    return "no player character right now";
        case Result::NotReady:    return "the inventory isn't ready yet";
        case Result::NoCashItem:  return "no cash item in your wallet (it's empty at $0)";
        case Result::Invalid:     return "that amount can't be applied (it has to leave at least $1)";
        case Result::AtLimit:     return "already full (the wallet holds at most $20,000)";
        case Result::Faulted:     return "the game code faulted; cash editing is off until you restart";
        case Result::NoOwnWallet: return "this character has no wallet of its own";
        case Result::Refused:     return "the game didn't take the payment";
        case Result::Unconfirmed: return "the game took the payment, but the balance didn't go up in time";
    }
    return "?";
}

constexpr uint32_t kImageSize = 0x0B06D000u;
constexpr uint32_t kMoneyItem = 0x7C407083u;      // joaat("currency_cash"): the item's type
constexpr uint32_t kBucketHash = 0x545AA73Au; // BuckMe bank
constexpr uint64_t kQtyOff = 0x18, kDefOff = 0x38, kDefHashOff = 0x08;
constexpr uint64_t kCashRva = 0x00B7C9E0;         // int64 (): the carried cash
constexpr uint64_t kBankRva = 0x00B7C910, kStashRva = 0x00B7C990, kTotalRva = 0x00B7CA30;
constexpr uint64_t kReadyRva = 0x00129270;
constexpr uint64_t kCurrencyDefRva = 0x03338D40;
constexpr uint64_t kForEachRva = 0x02EB7360;
constexpr uint64_t kItemLookupRva = 0x02EB6CA0;
constexpr uint64_t kCopy16Rva = 0x008D04C0, kNoopRva = 0x00004380;
constexpr uint64_t kHudRva = 0x00B7CA60;
constexpr uint64_t kInfoRva = 0x0AB56E38;
constexpr uint64_t kPedHandleOff = 0x9C;
constexpr uint64_t kEntityFromHandleRva = 0x050AB0D0;
constexpr int64_t kWalletCap = 20000;
constexpr int64_t kMaxCash = 2000000000LL;

// Worldsmith's real inventory payment transaction (ported from Kerosene src/wallet.cpp):
// credits the active character's own inventory via the game's transaction engine,
// which forces the live HUD cash counter to redraw immediately and works even from $0.
constexpr uint64_t kPedEntityRva = 0x0526E340;      // entity* (const 16-byte ped ref*)
constexpr uint64_t kInventoryCashRva = 0x00B7CA10;  // int64 (inventory*)
constexpr uint64_t kPayRva = 0x011FC930;            // void (query*, uint32* tx, uint32 item, int64 amount, uint32 reason, const uint8* flags)
constexpr uint64_t kNoTransactionRva = 0x0AB3CD80;  // uint32: "none" transaction id
constexpr uint64_t kQueryOff = 0x198;               // inventory -> transaction query
constexpr uint32_t kPayReason = 0xBC9403C8u;        // cash credit reason

struct Sig { uint32_t rva; uint8_t b[12]; };
const Sig kSigs[] = {
    {uint32_t(kHudRva), {0x48, 0x83, 0xEC, 0x48, 0x48, 0x8D, 0x44, 0x24, 0x40, 0x4C, 0x8D, 0x5C}},
    {uint32_t(kBankRva), {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0x1D, 0xA5, 0xFD, 0x09, 0x48}},
    {uint32_t(kStashRva), {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0x9D, 0xA4, 0xFD, 0x09, 0x48}},
    {uint32_t(kCashRva), {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0x4D, 0xA4, 0xFD, 0x09, 0x48}},
    {uint32_t(kTotalRva), {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x05, 0xFD, 0xA3, 0xFD, 0x09, 0x48}},
    {uint32_t(kReadyRva), {0x48, 0x89, 0xD0, 0x48, 0x85, 0xD2, 0x74, 0x0A, 0x89, 0xCA, 0x48, 0x89}},
    {uint32_t(kCurrencyDefRva), {0x56, 0x48, 0x8B, 0x05, 0x58, 0xE8, 0x87, 0x07, 0x48, 0x85, 0xC0, 0x74}},
    {uint32_t(kForEachRva), {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0xF8, 0x00, 0x00, 0x00}},
    {uint32_t(kItemLookupRva), {0x56, 0x57, 0x66, 0x85, 0xD2, 0x74, 0x6D, 0x0F, 0xB7, 0xD2, 0xC1, 0xE2}},
    {uint32_t(kCopy16Rva), {0x48, 0x85, 0xC9, 0x74, 0x08, 0xC5, 0xF8, 0x10, 0x02, 0xC5, 0xF8, 0x11}},
    {uint32_t(kNoopRva), {0xC3, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC}},
    {uint32_t(kEntityFromHandleRva), {0x48, 0x83, 0xEC, 0x28, 0xE8, 0x17, 0x00, 0x00, 0x00, 0x48, 0x85, 0xC0}},
};

const Sig kPaySigs[] = {
    {uint32_t(kPedEntityRva), {0x56, 0x48, 0x83, 0xEC, 0x20, 0xE8, 0x86, 0x8F, 0x1C, 0xFB, 0x48, 0x85}},
    {uint32_t(kInventoryCashRva), {0x48, 0x85, 0xC9, 0x74, 0x10, 0xBA, 0x83, 0x70, 0x40, 0x7C, 0x41, 0xB8}},
    {uint32_t(kPayRva), {0x4D, 0x85, 0xC9, 0x0F, 0x8F, 0xA7, 0x7E, 0xCC, 0x01, 0x8B, 0x05, 0x41}},
};

using PedEntityFn = uint64_t(__fastcall*)(const Ped* ref);
using InventoryCashFn = int64_t(__fastcall*)(uint64_t inventory);
using PayFn = void(__fastcall*)(uint64_t query, uint32_t* transaction, uint32_t item, int64_t amount, uint32_t reason, const uint8_t* flags);

struct Purse {
    uint64_t inventory = 0, storage = 0, query = 0;
    uint32_t id = 0;
};

using BalanceFn = int64_t(__fastcall*)();
using ReadyFn = uint32_t(__fastcall*)(uint32_t id, uint64_t storage);
using CurrencyDefFn = void*(__fastcall*)(uint32_t hash);
using ForEachFn = void(__fastcall*)(uint64_t owner, void* definition, void* callback);
using ItemLookupFn = uint64_t(__fastcall*)(uint64_t items, uint16_t count, uint32_t type, uint32_t variant);
using HudFn = void(__fastcall*)(int64_t total, int64_t cash, int64_t stash, int64_t bank);
using EntityFn = uint64_t(__fastcall*)(uint32_t handle);

struct alignas(16) Callback {
    void* payload[10];
    void* invoke;
    void* copy;
    void* destroy;
};
static_assert(offsetof(Callback, invoke) == 0x50, "callback layout");
static_assert(offsetof(Callback, destroy) == 0x60, "callback layout");

struct Scan {
    ItemLookupFn lookup;
    uint32_t count;
    uint64_t items[8];
};

uint64_t g_base = 0;
int g_state = 0;
int g_payState = 0;
bool g_faulted = false;
std::string g_why;

void vlog(const char* fmt, ...) {
    char line[400];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    char prefixed[420];
    snprintf(prefixed, sizeof prefixed, "wallet: %s", line);
    logLine(prefixed);
}

bool readable(uint64_t p, size_t n) {
    if (p < 0x10000 || p + n < p) return false;
    MEMORY_BASIC_INFORMATION mi;
    for (uint64_t q = p & ~0xFFFull; q < p + n; q += 0x1000)
        if (!VirtualQuery(reinterpret_cast<void*>(q), &mi, sizeof(mi)) || mi.State != MEM_COMMIT ||
            (mi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) || !(mi.Protect & 0xEE))
            return false;
    return true;
}

bool peek(uint64_t p, void* out, size_t n) {
    if (!readable(p, n)) return false;
    memcpy(out, reinterpret_cast<const void*>(p), n);
    return true;
}

bool check() {
    if (g_state) return g_state > 0;
    g_state = -1;
    g_base = reinterpret_cast<uint64_t>(getGameBase());
    uint32_t pe = 0, stamp = 0, size = 0;
    if (!g_base || !peek(g_base + 0x3C, &pe, 4) || pe < 0x40 || pe > 0x1000 || !peek(g_base + pe + 8, &stamp, 4) ||
        !peek(g_base + pe + 0x18 + 0x38, &size, 4)) {
        g_why = "the game image can't be read";
        return false;
    }
    if (stamp != 1794606036u || size != kImageSize) {
        g_why = "needs game build 1.0.2.1";
        return false;
    }
    for (const Sig& s : kSigs) {
        uint8_t now[12] = {};
        if (!peek(g_base + s.rva, now, 12) || memcmp(now, s.b, 12) != 0) {
            char line[128];
            snprintf(line, sizeof line, "locked: the bytes at RVA %08X don't match", s.rva);
            g_why = line;
            vlog("%s", line);
            return false;
        }
    }
    g_state = 1;
    vlog("bound (image %llX)", static_cast<unsigned long long>(g_base));
    return true;
}

bool guardedBalance(uint64_t rva, int64_t* out) {
    __try {
        *out = reinterpret_cast<BalanceFn>(g_base + rva)();
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
bool guardedHud(int64_t total, int64_t cash, int64_t stash, int64_t bank) {
    __try {
        reinterpret_cast<HudFn>(g_base + kHudRva)(total, cash, stash, bank);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
bool guardedPed(uint64_t* out) {
    *out = 0;
    __try {
        const uint64_t info = *reinterpret_cast<const uint64_t*>(g_base + kInfoRva);
        if (!info) return false;
        const uint32_t handle = *reinterpret_cast<const uint32_t*>(info + kPedHandleOff);
        if (!handle) return false;
        *out = reinterpret_cast<EntityFn>(g_base + kEntityFromHandleRva)(handle);
        return *out != 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *out = 0;
        return false;
    }
}
uint32_t __fastcall collectItem(void* payload, uint64_t element, uint32_t variant) {
    Scan* scan = *static_cast<Scan**>(payload);
    const uint64_t list = *reinterpret_cast<const uint64_t*>(element + 0x08);
    const uint16_t count = *reinterpret_cast<const uint16_t*>(element + 0x10);
    const uint64_t item = scan->lookup(list, count, kMoneyItem, variant);
    if (item && scan->count < 8) scan->items[scan->count++] = item;
    return 1;
}
int guardedCollect(uint64_t ped, Scan* scan) {
    __try {
        const uint32_t id = *reinterpret_cast<const uint32_t*>(ped + 0x0C);
        const uint64_t storage = *reinterpret_cast<const uint64_t*>(ped + 0x10);
        if (!reinterpret_cast<ReadyFn>(g_base + kReadyRva)(id, storage)) return 1;
        void* def = reinterpret_cast<CurrencyDefFn>(g_base + kCurrencyDefRva)(kBucketHash);
        if (!def) return 2;
        Callback cb{};
        cb.payload[0] = scan;
        cb.invoke = reinterpret_cast<void*>(&collectItem);
        cb.copy = reinterpret_cast<void*>(g_base + kCopy16Rva);
        cb.destroy = reinterpret_cast<void*>(g_base + kNoopRva);
        reinterpret_cast<ForEachFn>(g_base + kForEachRva)(ped, def, &cb);
        return 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 3;
    }
}

Result faulted(const char* where);
Result faulted(const char* where) {
    g_faulted = true;
    vlog("%s faulted; cash editing is off for this session", where);
    return Result::Faulted;
}

struct BankSnapshot {
    uint64_t player=0, address=0;
    int64_t first=0, total=0, stacks=0;
    unsigned count=0;
};
Result readBank(BankSnapshot& snapshot){
    if(g_faulted) return Result::Faulted;
    if(!check()) return Result::Unsupported;
    uint64_t ped = 0;
    if (!guardedPed(&ped)) return Result::NoPlayer;
    Scan scan{};
    scan.lookup = reinterpret_cast<ItemLookupFn>(g_base + kItemLookupRva);
    const int walked = guardedCollect(ped, &scan);
    if (walked == 3) return faulted("the inventory walk");
    if (walked != 0) return Result::NotReady;
    if (scan.count == 0) return Result::NoCashItem;

    int64_t q[8] = {};
    for (uint32_t k = 0; k < scan.count; ++k) {
        uint64_t def = 0;
        uint32_t type = 0;
        if (!peek(scan.items[k] + kDefOff, &def, 8) || !def || !peek(def + kDefHashOff, &type, 4) || type != kMoneyItem ||
            !peek(scan.items[k] + kQtyOff, &q[k], 8) || q[k] < 0 || q[k] > 1000000000000LL) {
            vlog("blocked: a cash item failed its checks (type %08X)", type);
            return Result::Invalid;
        }
    }
    int64_t sum=0,bank=0;
    for(uint32_t i=0;i<scan.count;i++) sum+=q[i];
    if(!guardedBalance(kBankRva,&bank)) return Result::NotReady;
    snapshot={ped,scan.items[0]+kQtyOff,q[0],bank,sum,scan.count};
    return Result::Ok;
}
void reportBank(const BankSnapshot& s){
    vlog("BuckMe read: first=%lld other=%lld aggregate=%lld stacks=%u",
      s.first,s.stacks-s.first,s.total,s.count);
}
#include "buckme.h"
Result deposit(int amount,bool (*prepare)(),void (*serviceFrame)(),int& credited){
    credited=0;
    if(amount<=0) return Result::Invalid;
    if(g_faulted || !check()) return Result::Unsupported;
    for(const auto& sig:kBankPaySigs){
        uint8_t bytes[12]{};
        if(!peek(g_base+sig.rva,bytes,12) || memcmp(bytes,sig.b,12)){
            vlog("BuckMe transaction unsupported at %08X",sig.rva);
            return Result::Unsupported;
        }
    }
    Purse p{};
    if(!guardedPed(&p.inventory)) return Result::NoPlayer;
    if(!peek(p.inventory+12,&p.id,4) || !peek(p.inventory+16,&p.storage,8) ||
       !peek(p.inventory+kQueryOff,&p.query,8) || !readable(p.query,8)) return Result::NotReady;
    int64_t before=0,fits=0;
    if(!guardedBalance(kBankRva,&before) || before<0) return Result::NotReady;
    if(before>=999999999) return Result::AtLimit;
    if(!prepare()) return Result::NotReady;
    int status=guardedBankPay(p,std::min<int64_t>(amount,999999999-before),&fits);
    vlog("BuckMe transaction before=%lld requested=%d fits=%lld status=%d",before,amount,fits,status);
    if(status==3) return faulted("BuckMe transaction");
    if(status==1) return Result::NotReady;
    if(status==2) return Result::Refused;
    if(status==4) return Result::AtLimit;
    if(status || fits<1 || fits>amount) return Result::Unconfirmed;
    const auto started=GetTickCount64();
    do {
        WAIT(0);
        serviceFrame();
        uint64_t current=0;
        int64_t after=0;
        if(!guardedPed(&current) || current!=p.inventory || !guardedBalance(kBankRva,&after)) return Result::Unconfirmed;
        if(after==before+fits){
            credited=int(fits);
            return Result::Ok;
        }
    } while(GetTickCount64()-started<3000);
    return Result::Unconfirmed;
}
}  // namespace wallet
namespace wallet {
int guardedPay(const Purse& p, int64_t amount) {
    __try {
        if (!reinterpret_cast<ReadyFn>(g_base + kReadyRva)(p.id, p.storage)) return 1;
        const uint32_t none = *reinterpret_cast<const uint32_t*>(g_base + kNoTransactionRva);
        uint32_t transaction = none;
        const uint8_t flags = 0;
        reinterpret_cast<PayFn>(g_base + kPayRva)(p.query, &transaction, kMoneyItem, amount, kPayReason, &flags);
        return transaction != none ? 0 : 2;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 3;
    }
}

bool creditSupported() {
    if (g_faulted || !check()) return false;
    if (!g_payState) {
        g_payState = 1;
        for (const Sig& s : kPaySigs) {
            uint8_t now[12] = {};
            if (!peek(g_base + s.rva, now, 12) || memcmp(now, s.b, 12) != 0) {
                vlog("real payment tx disabled: RVA %08X mismatch", s.rva);
                g_payState = -1;
                break;
            }
        }
        if (g_payState > 0) vlog("real payment transaction bound (kPayRva)");
    }
    return g_payState > 0;
}
Result cash(int amount,bool (*prepare)(),void (*service)(),int& credited){
 credited=0;
 if(!creditSupported())return Result::Unsupported;
 Purse p{};
 if(!guardedPed(&p.inventory))return Result::NoPlayer;
 if(!peek(p.inventory+12,&p.id,4)||!peek(p.inventory+16,&p.storage,8)||
    !peek(p.inventory+kQueryOff,&p.query,8)||!readable(p.query,8))return Result::NotReady;
 int64_t before=0;
 if(!guardedBalance(kCashRva,&before)||before<0)return Result::NotReady;
 if(before>=kWalletCap)return Result::AtLimit;
 auto pay=std::min<int64_t>(amount,kWalletCap-before);
 if(!prepare())return Result::NotReady;
 int status=guardedPay(p,pay);
 if(status==3)return faulted("cash payment");
 if(status)return Result::Refused;
 auto start=GetTickCount64();
 do{
    WAIT(0);service();
    uint64_t current=0;int64_t after=0;
    if(!guardedPed(&current)||current!=p.inventory||!guardedBalance(kCashRva,&after))return Result::Unconfirmed;
    if(after==before+pay){
       credited=int(pay);
       int64_t bank=0,stash=0,total=0;
       if(guardedBalance(kBankRva,&bank)&&guardedBalance(kStashRva,&stash)&&guardedBalance(kTotalRva,&total))
          guardedHud(total,after,stash,bank);
       return Result::Ok;
    }
 }while(GetTickCount64()-start<3000);
 return Result::Unconfirmed;
}
}
