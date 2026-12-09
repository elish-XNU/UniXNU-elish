/* Early XNU USB-only probe. No UFS command is issued. */
#include <kern/backtrace.h>
#include <kern/clock.h>
#include <kern/cpu_number.h>
#include <kern/debug.h>
#include <kern/processor.h>
#include <kern/sched_prim.h>
#include <kern/startup.h>
#include <machine/machine_routines.h>
#include <pexpert/pexpert.h>
#include <sys/proc.h>
#include <sys/proc_internal.h>
#include <sys/signal.h>
#include <sys/sysctl.h>
#include <sys/vm.h>
#include <mach/arm/thread_status.h>
#include <mach/mach_time.h>
#include <QcomXnuUsbDebug.h>
#if ELISH_OWNER_ROOT_TRACE
#include <sys/proc.h>
extern volatile int native_owner_root_apple_autherr, native_owner_root_accepted, native_owner_root_readonly;
extern volatile int native_owner_cache_stage, native_owner_cache_status, native_owner_cache_authorized;
extern volatile int native_owner_cache_root_recheck;
#endif
#if ELISH_OWNER_DATA_TRACE
extern volatile int native_owner_data_stage, native_owner_data_status;
#endif
#if ELISH_DSP_TRACE
extern volatile int32_t native_adsp_stats[16], t970_sensors[16], t970_accel[8];
#endif
#if ELISH_LEGACY_DISPLAY_TRACE
extern volatile uint32_t native_legacy_stage, native_legacy_probe_match, native_legacy_dt_attached,
    native_legacy_registration_calls, native_legacy_gop_width, native_legacy_gop_height;
extern volatile int native_legacy_start_result;
extern volatile uint32_t native_legacy_client_calls, native_legacy_swap_accepted_count,
    native_legacy_swap_rejected_count, native_legacy_transfer_calls, native_legacy_retirement_calls;
extern volatile int native_legacy_transfer_status;
extern volatile uint64_t native_legacy_transfer_bytes;
extern volatile uint32_t native_legacy_formats[10];
extern volatile uint64_t native_legacy_early_failures, native_legacy_swap_timeouts;
extern volatile uint64_t native_legacy_copy_sum, native_legacy_copy_max;
extern volatile uint64_t native_legacy_vsync_events[6], native_gop_gpu_completions, native_gop_gpu_abandoned;
extern volatile uint64_t native_gop_wait_stats[7];
extern volatile uint32_t native_gop_wait_reasons[4];
extern volatile uint64_t native_gop_complete_calls, native_gop_complete_errors;
extern volatile uint32_t arm_smmu_attach_calls, arm_smmu_attach_ok, arm_smmu_attach_fail;
extern volatile uint32_t arm_smmu_attach_sid[8], arm_smmu_attach_cnt[8];
extern volatile uint32_t native_gpu_smmu_attach_calls, native_gpu_smmu_attach_status;
extern volatile uint32_t native_gmu_smmu_attach_calls, native_gmu_smmu_attach_status;
extern volatile uint32_t native_adreno_ib_submit_words, native_adreno_ib_reg_value, native_adreno_ib_base_lo;
extern volatile uint32_t native_adreno_submit_dump[8];
extern volatile unsigned native_legacy_vsync_hz;
#endif
#if ELISH_GPU_TRACE
extern char native_gpu_rows[31][120];
extern volatile uint32_t native_gpu_changes, native_gpu_step;
extern volatile int native_gpu_addon_stage, native_gpu_addon_status, native_gpu_addon2_stage, native_gpu_addon2_status;
extern volatile int native_gpu_addon3_stage, native_gpu_addon3_status;
extern volatile int native_gpu_addon_files, native_gpu_addon_written, native_gpu_addon_same, native_gpu_addon_failed;
extern volatile int native_gpu_addon_error;
#endif

extern int snprintf(char *, size_t, const char *, ...) __printflike(3, 4);
extern int qcom_usb_debug_control_take_reboot(void);

#if ELISH_GPU_TRACE
/* The driver records who asked for MetalPluginName and who opened its accelerator, and with what verdicts. */
struct elish_gpu_asker { char name[20]; uint32_t reads; };
struct elish_gpu_open { char name[20]; uint32_t type, macf, res, attach, foreign; };
/* Prefix of the driver's native_adreno_metal_diag: the plugin writes progress marks into the shared device. */
struct elish_gpu_diag {
    uint32_t opens, busy, bad, closes, reports, property_reads, foreign_opens, foreign_type, name_reads, calls,
        last_selector, last_status, ext_entries, ext_selector, ext_status, ext_in, ext_out, tunnel_calls, probes;
    uint32_t sel_bits[8];
    uint32_t mb_maps, mb_calls, marks_total, marks[16];
    uint32_t chk_macf, chk_res, chk_type, type_pass_lo, type_pass_hi, attach_status, inflight, inflight_since_calls,
        forced_unmaps;
    char opener[3][17];
    char reader[3][17];
    char name_reader[17];
    char starter[3][17];
    char report[192];
    char report2[192];
    uint32_t grants;
};
extern struct elish_gpu_asker native_adreno_metal_askers[12];
extern struct elish_gpu_open native_adreno_open_log[8];
extern volatile uint32_t native_adreno_open_log_count;
extern struct elish_gpu_diag native_adreno_metal_diag;
extern char native_adreno_metal_rows[48][96];
/* The driver's last four submitted IBs (fence, iova low/high, bytes, first 28 words) and the
 * stall snapshot (fault words, three 17-word IB windows, mapping handles). */
extern volatile uint32_t native_adreno_ib_log[4][4 + 28], native_adreno_ib_log_count;
extern volatile uint32_t native_adreno_ib_used[4];
extern volatile uint32_t native_adreno_tu_log[4][7], native_adreno_tu_count;
extern volatile uint32_t native_adreno_ib_stop[16];
extern volatile uint32_t native_adreno_ib_owner[64][4], native_adreno_ib_owner_count;
extern void native_gpu_hang_ib(uint64_t *, uint32_t *);
extern void native_gpu_a2d_scan(uint64_t, uint32_t, char *, size_t);
extern void native_gpu_ib_writes(uint64_t, uint32_t, char *, size_t);
extern void native_gpu_addr_report(uint64_t, char *, size_t);
extern void native_gpu_smmu_dump(char *, size_t);
extern uint32_t native_adreno_ib_one, native_adreno_ib_drop_tail, native_adreno_ib_cut_pct;
extern volatile uint32_t native_gpu_smmu_pre[16], native_gpu_smmu_post[16];
extern volatile uint32_t native_adreno_clean_stats[4];
extern void native_gpu_smmu_fault_ack(void);
extern volatile uint32_t native_adreno_cpib_log[4][8][10], native_adreno_cpib_count[4];
extern volatile uint32_t native_adreno_stall_mem[4 + 3 * 17 + 4], native_adreno_stall[32];
extern void native_gpu_driver_report(char *, size_t);
extern void native_gpu_iova_report(char *, size_t);
extern void native_gpu_ib_report(char *, size_t, char *, size_t);
extern void native_gpu_ib_at_report(uint64_t, uint32_t, char *, size_t, char *, size_t);
extern void native_gpu_ring_ib_report(char *, size_t);

/* The GPU probe runs before launchd; its rows otherwise reach CDC only at the timed reset. */
static void elish_gpu_report(unsigned at)
{
    char text[1200];
    int length = snprintf(text, sizeof(text),
        "ELISH GPU: at=%us step=%u chg=%u addon=%d/%d,%d/%d,%d/%d files=%d w=%d eq=%d x=%d e=%d | %s | %s | %s | %s | %s | %s | %s | %s | %s\n",
        at, native_gpu_step, native_gpu_changes,
        native_gpu_addon_stage, native_gpu_addon_status, native_gpu_addon2_stage, native_gpu_addon2_status,
        native_gpu_addon3_stage, native_gpu_addon3_status, native_gpu_addon_files, native_gpu_addon_written,
        native_gpu_addon_same, native_gpu_addon_failed, native_gpu_addon_error,
        native_gpu_rows[0], native_gpu_rows[24], native_gpu_rows[17], native_gpu_rows[19], native_gpu_rows[18],
        native_gpu_rows[26], native_gpu_rows[27], native_gpu_rows[28], native_gpu_rows[25]);
    if (length > 0 && (size_t)length < sizeof(text)) {
        (void)qcom_usb_debug_write(text, (size_t)length);
        (void)qcom_usb_debug_wait_drained(300);
    }
    {
        static unsigned dumps;
        char dump[1400];
        native_gpu_smmu_dump(dump, sizeof(dump));
        length = snprintf(text, sizeof(text), "ELISH SMMU: %s\n", dump);
        if (length > 0 && (size_t)length < sizeof(text)) {
            (void)qcom_usb_debug_write(text, (size_t)length);
            (void)qcom_usb_debug_wait_drained(300);
        }
        if (dumps++ == 0) native_gpu_smmu_fault_ack();
    }
    if (native_gpu_smmu_pre[15] || native_gpu_smmu_post[15]) {
        const volatile uint32_t *p = native_gpu_smmu_post[15] ? native_gpu_smmu_post : native_gpu_smmu_pre;
        const char *tag = native_gpu_smmu_post[15] ? "post" : "pre";
        length = snprintf(text, sizeof(text),
            "ELISH SMMU %s: cr0=%08x cr1=%08x id0=%08x gfsr=%08x smr=%08x,%08x,%08x,%08x s2cr=%08x,%08x,%08x,%08x cb=%08x,%08x,%08x\n",
            tag, p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7], p[8], p[9], p[10], p[11], p[12], p[13], p[14]);
        if (length > 0 && (size_t)length < sizeof(text)) {
            (void)qcom_usb_debug_write(text, (size_t)length);
            (void)qcom_usb_debug_wait_drained(300);
        }
    }
    if (native_gpu_rows[23][0]) {
        length = snprintf(text, sizeof(text), "ELISH GPUP: %s\n", native_gpu_rows[23]);
        if (length > 0 && (size_t)length < sizeof(text)) {
            (void)qcom_usb_debug_write(text, (size_t)length);
            (void)qcom_usb_debug_wait_drained(300);
        }
    }
    length = 0;
    for (unsigned i = 0; i < 12; ++i)
        if (native_adreno_metal_askers[i].name[0])
            length += snprintf(text + length, sizeof(text) - (size_t)length, " %s:%u",
                               native_adreno_metal_askers[i].name, native_adreno_metal_askers[i].reads);
    if (length > 0) {
        static const char prefix[] = "ELISH GPU ASK:";
        (void)qcom_usb_debug_write(prefix, sizeof(prefix) - 1);
        (void)qcom_usb_debug_write(text, (size_t)length);
        (void)qcom_usb_debug_write("\n", 1);
        (void)qcom_usb_debug_wait_drained(300);
    }
    length = snprintf(text, sizeof(text),
        "ELISH GPU DIAG: marks=%u bad=%u grants=%u attach=%u macf=%x res=%x | %s | %s\n",
        native_adreno_metal_diag.marks_total, native_adreno_metal_diag.bad, native_adreno_metal_diag.grants,
        native_adreno_metal_diag.attach_status, native_adreno_metal_diag.chk_macf, native_adreno_metal_diag.chk_res,
        native_adreno_metal_diag.report, native_adreno_metal_diag.report2);
    if (length > 0 && (size_t)length < sizeof(text)) {
        (void)qcom_usb_debug_write(text, (size_t)length);
        (void)qcom_usb_debug_wait_drained(300);
    }
    for (unsigned row = 0; row < 48; ++row) {
        if (!native_adreno_metal_rows[row][0]) continue;
        length = snprintf(text, sizeof(text), "ELISH GPU ROW %02u: %.95s\n", row, native_adreno_metal_rows[row]);
        (void)qcom_usb_debug_write(text, (size_t)length);
        (void)qcom_usb_debug_wait_drained(300);
    }
    length = snprintf(text, sizeof(text), "ELISH GPU OPEN: n=%u", native_adreno_open_log_count);
    for (unsigned i = 0; i < 8 && length > 0 && (size_t)length < sizeof(text) - 80; ++i) {
        const struct elish_gpu_open *o = &native_adreno_open_log[i];
        if (!o->name[0]) continue;
        length += snprintf(text + length, sizeof(text) - (size_t)length, " %s t%x m%x r%x a%x f%x",
                           o->name, o->type, o->macf, o->res, o->attach, o->foreign);
    }
    if (length > 0 && (size_t)length < sizeof(text)) {
        (void)qcom_usb_debug_write(text, (size_t)length);
        (void)qcom_usb_debug_write("\n", 1);
        (void)qcom_usb_debug_wait_drained(300);
    }
    length = snprintf(text, sizeof(text), "ELISH GPU MARK: n=%u ok=%u bad=%u busy=%u", native_adreno_metal_diag.marks_total,
                      native_adreno_metal_diag.opens, native_adreno_metal_diag.bad, native_adreno_metal_diag.busy);
    for (unsigned i = 0; i < 16 && (size_t)length < sizeof(text) - 12; ++i)
        length += snprintf(text + length, sizeof(text) - (size_t)length, " %x", native_adreno_metal_diag.marks[i]);
    if (length > 0 && (size_t)length < sizeof(text)) {
        (void)qcom_usb_debug_write(text, (size_t)length);
        (void)qcom_usb_debug_write("\n", 1);
        (void)qcom_usb_debug_wait_drained(300);
    }
    /* The last two Turnip submissions' IBs: base, byte size and the first 32 bytes. */
    if (native_adreno_ib_log_count) {
        const uint32_t newest = native_adreno_ib_log_count - 1;
        for (unsigned back = 0; back < 2 && back < native_adreno_ib_log_count; ++back) {
            const volatile uint32_t *r = native_adreno_ib_log[(newest - back) & 3];
            char line[256];
            int n = snprintf(line, sizeof(line), "ELISH IB %u: fence=%u base=%08x%08x size=%u ib-valid=%u ib-req=%u mode=%u/%u/%u stop=%u/%08x/%u head=",
                             back, r[0], r[2], r[1], r[3], native_adreno_ib_used[0], native_adreno_ib_used[1],
                             native_adreno_ib_one, native_adreno_ib_drop_tail, native_adreno_ib_cut_pct,
                             native_adreno_ib_stop[0], native_adreno_ib_stop[1], native_adreno_ib_stop[2]);
            {
                char more[96];
                const int m = snprintf(more, sizeof more, "pub=%u bos %u MiB %u us\n",
                                       native_adreno_clean_stats[0], native_adreno_clean_stats[1], native_adreno_clean_stats[2]);
                if (n > 0 && (size_t)n < sizeof(line) - 1) { line[n - 1] = '\n'; line[n] = 0; }
                if (m > 0 && (size_t)m < sizeof more) {
                    (void)qcom_usb_debug_write(more, (size_t)m);
                    (void)qcom_usb_debug_wait_drained(300);
                }
            }
            for (unsigned k = 4; k < 12 && n > 0 && (size_t)n < sizeof(line) - 9; ++k)
                n += snprintf(line + n, sizeof(line) - (size_t)n, "%08x", r[k]);
            if (n > 0 && (size_t)n < sizeof(line) - 1) {
                line[n++] = '\n';
                line[n] = 0;
                (void)qcom_usb_debug_write(line, (size_t)n);
                (void)qcom_usb_debug_wait_drained(300);
            }
            if (back == 0) {
                const uint64_t dump_base = (uint64_t)r[2] << 32 | r[1];
                for (unsigned off = 0; off < 192; off += 64) {
                    char draw[1024], dparse[64];
                    native_gpu_ib_at_report(dump_base, off, draw, sizeof(draw), dparse, sizeof(dparse));
                    (void)qcom_usb_debug_write("ELISH IBX: ", 11);
                    (void)qcom_usb_debug_write(draw, strlen(draw));
                    (void)qcom_usb_debug_write("\n", 1);
                    (void)qcom_usb_debug_wait_drained(300);
                }
            }
            if (back == 0 && native_adreno_ib_used[0] > 4) {
                char vraw[1024], vpm4[512];
                const uint64_t base = (uint64_t)r[2] << 32 | r[1];
                native_gpu_ib_at_report(base, native_adreno_ib_used[0] - 4, vraw, sizeof(vraw), vpm4, sizeof(vpm4));
                (void)qcom_usb_debug_write("ELISH IBV: ", 11);
                (void)qcom_usb_debug_write(vraw, strlen(vraw));
                (void)qcom_usb_debug_write("\n", 1);
                (void)qcom_usb_debug_wait_drained(300);
                (void)qcom_usb_debug_write("ELISH PM4V: ", 12);
                (void)qcom_usb_debug_write(vpm4, strlen(vpm4));
                (void)qcom_usb_debug_write("\n", 1);
                (void)qcom_usb_debug_wait_drained(300);
            }
        }
    }
    for (unsigned i = 0; i < native_adreno_tu_count && i < 4; ++i) {
        char line[320];
        int n = snprintf(line, sizeof(line), "ELISH TU %u: offset=%u size=%u valid=%u firstpkt=%u stop=%u/%08x trace=%u:%08x,%u:%08x,%u:%08x,%u:%08x\n", i,
                         native_adreno_tu_log[i][0], native_adreno_tu_log[i][1], native_adreno_tu_log[i][2],
                         native_adreno_tu_log[i][4], native_adreno_tu_log[i][5], native_adreno_tu_log[i][6] & 0xfffffff,
                         native_adreno_ib_stop[3], native_adreno_ib_stop[4], native_adreno_ib_stop[5], native_adreno_ib_stop[6],
                         native_adreno_ib_stop[7], native_adreno_ib_stop[8], native_adreno_ib_stop[9], native_adreno_ib_stop[10]);
        if (n > 0 && (size_t)n < sizeof(line)) {
            (void)qcom_usb_debug_write(line, (size_t)n);
            (void)qcom_usb_debug_wait_drained(300);
        }
    }
    {
        uint64_t hb = 0;
        uint32_t hr = 0;
        static uint64_t dumped;
        static unsigned dumps;
        native_gpu_hang_ib(&hb, &hr);
        if (hb && hb != dumped && dumps < 3) {
            dumped = hb;
            ++dumps;
            char line[160];
            int n = snprintf(line, sizeof(line), "ELISH HIB: base=%llx rem=%u\n", (unsigned long long)hb, hr);
            if (n > 0 && (size_t)n < sizeof(line)) {
                (void)qcom_usb_debug_write(line, (size_t)n);
                (void)qcom_usb_debug_wait_drained(300);
            }
            for (unsigned c = 0; c < 96; ++c) {
                char draw[1024], dparse[64];
                native_gpu_ib_at_report(hb, c * 64, draw, sizeof(draw), dparse, sizeof(dparse));
                (void)qcom_usb_debug_write("ELISH HIBX: ", 12);
                (void)qcom_usb_debug_write(draw, strlen(draw));
                (void)qcom_usb_debug_write("\n", 1);
                (void)qcom_usb_debug_wait_drained(300);
            }
            unsigned found = 0;
            for (unsigned e = 0; e < native_adreno_ib_owner_count && e < 64; ++e)
                if (native_adreno_ib_owner[e][1] == (uint32_t)hb && native_adreno_ib_owner[e][2] == (uint32_t)(hb >> 32)) {found = e + 1; break;}
            if (found)
                n = snprintf(line, sizeof(line), "ELISH HIW: submit=%u bytes=%u\n",
                             native_adreno_ib_owner[found - 1][0], native_adreno_ib_owner[found - 1][3]);
            else
                n = snprintf(line, sizeof(line), "ELISH HIW: not in the owner ring\n");
            if (n > 0 && (size_t)n < sizeof(line)) {
                (void)qcom_usb_debug_write(line, (size_t)n);
                (void)qcom_usb_debug_wait_drained(300);
            }
            if (found) {
                const uint32_t total = native_adreno_ib_owner[found - 1][3] / 4;
                const uint32_t stop = total > hr ? total - hr : 0;
                n = snprintf(line, sizeof(line), "ELISH AHIB: total=%u stop=%u\n", total, stop);
                if (n > 0 && (size_t)n < sizeof(line)) {
                    (void)qcom_usb_debug_write(line, (size_t)n);
                    (void)qcom_usb_debug_wait_drained(300);
                }
                if (total > 64) {
                    char draw[1024], dparse[64];
                    native_gpu_ib_at_report(hb, total - 64, draw, sizeof(draw), dparse, sizeof(dparse));
                    (void)qcom_usb_debug_write("ELISH HIBT: ", 12);
                    (void)qcom_usb_debug_write(draw, strlen(draw));
                    (void)qcom_usb_debug_write("\n", 1);
                    (void)qcom_usb_debug_wait_drained(300);
                }
                char scan[1024];
                native_gpu_ib_writes(hb, stop, scan, sizeof(scan));
                (void)qcom_usb_debug_write("ELISH HIWT: ", 12);
                (void)qcom_usb_debug_write(scan, strlen(scan));
                (void)qcom_usb_debug_write("\n", 1);
                (void)qcom_usb_debug_wait_drained(300);
                native_gpu_addr_report(0x2002b000ull, scan, sizeof(scan));
                (void)qcom_usb_debug_write("ELISH AMB: ", 11);
                (void)qcom_usb_debug_write(scan, strlen(scan));
                (void)qcom_usb_debug_write("\n", 1);
                (void)qcom_usb_debug_wait_drained(300);
                native_gpu_a2d_scan(hb, stop, scan, sizeof(scan));
                (void)qcom_usb_debug_write("ELISH AHIS: ", 12);
                (void)qcom_usb_debug_write(scan, strlen(scan));
                (void)qcom_usb_debug_write("\n", 1);
                (void)qcom_usb_debug_wait_drained(300);
            }
        }
    }
    for (unsigned s = 0; s < 4; ++s) {
        for (unsigned n = 0; n < native_adreno_cpib_count[s] && n < 8; ++n) {
            const volatile uint32_t *p = native_adreno_cpib_log[s][n];
            char line[256];
            int len = snprintf(line, sizeof(line),
                "ELISH CPIB f=%u off=%u base=%08x%08x size=%u owner=%x tgt=%x tbase=%08x%08x tbytes=%u bad=%u\n",
                native_adreno_ib_log[s][0], p[0], p[2], p[1], p[3], p[9], p[4], p[6], p[5], p[7], p[8]);
            if (len > 0 && (size_t)len < sizeof(line)) {
                (void)qcom_usb_debug_write(line, (size_t)len);
                (void)qcom_usb_debug_wait_drained(300);
            }
        }
    }
    {
        char line[800];
        int n = snprintf(line, sizeof(line), "ELISH STALLMEM: fence=%u n=%u", native_adreno_stall[0], native_adreno_stall[1]);
        for (unsigned k = 0; k < 4 + 3 * 17 + 4 && n > 0 && (size_t)n < sizeof(line) - 10; ++k)
            n += snprintf(line + n, sizeof(line) - (size_t)n, " %08x", native_adreno_stall_mem[k]);
        if (n > 0 && (size_t)n < sizeof(line) - 1) {
            line[n++] = '\n';
            line[n] = 0;
            (void)qcom_usb_debug_write(line, (size_t)n);
            (void)qcom_usb_debug_wait_drained(300);
        }
    }
    {
        char line[512];
        native_gpu_driver_report(line, sizeof(line));
        (void)qcom_usb_debug_write("ELISH DRV: ", 11);
        (void)qcom_usb_debug_write(line, strlen(line));
        (void)qcom_usb_debug_write("\n", 1);
        (void)qcom_usb_debug_wait_drained(300);
        native_gpu_iova_report(line, sizeof(line));
        (void)qcom_usb_debug_write("ELISH IOVA: ", 12);
        (void)qcom_usb_debug_write(line, strlen(line));
        (void)qcom_usb_debug_write("\n", 1);
        (void)qcom_usb_debug_wait_drained(300);
        (void)qcom_usb_debug_write("ELISH CPSTATE: ", 15);
        (void)qcom_usb_debug_write(native_gpu_rows[20], strlen(native_gpu_rows[20]));
        (void)qcom_usb_debug_write("\n", 1);
        (void)qcom_usb_debug_wait_drained(300);
        char raw[1024], pm4[512];
        native_gpu_ib_report(raw, sizeof(raw), pm4, sizeof(pm4));
        (void)qcom_usb_debug_write("ELISH IBDUMP: ", 14);
        (void)qcom_usb_debug_write(raw, strlen(raw));
        (void)qcom_usb_debug_write("\n", 1);
        (void)qcom_usb_debug_wait_drained(300);
        (void)qcom_usb_debug_write("ELISH PM4: ", 11);
        (void)qcom_usb_debug_write(pm4, strlen(pm4));
        (void)qcom_usb_debug_write("\n", 1);
        (void)qcom_usb_debug_wait_drained(300);
        native_gpu_ib_at_report(0x25e36000ull, 190, raw, sizeof(raw), pm4, sizeof(pm4));
        (void)qcom_usb_debug_write("ELISH IB@190: ", 14);
        (void)qcom_usb_debug_write(raw, strlen(raw));
        (void)qcom_usb_debug_write("\n", 1);
        (void)qcom_usb_debug_wait_drained(300);
        (void)qcom_usb_debug_write("ELISH PM4@190: ", 15);
        (void)qcom_usb_debug_write(pm4, strlen(pm4));
        (void)qcom_usb_debug_write("\n", 1);
        (void)qcom_usb_debug_wait_drained(300);
        native_gpu_ib_at_report(0x25e36000ull, 4032, raw, sizeof(raw), pm4, sizeof(pm4));
        (void)qcom_usb_debug_write("ELISH IB@4032: ", 15);
        (void)qcom_usb_debug_write(raw, strlen(raw));
        (void)qcom_usb_debug_write("\n", 1);
        (void)qcom_usb_debug_wait_drained(300);
        (void)qcom_usb_debug_write("ELISH PM4@4032: ", 16);
        (void)qcom_usb_debug_write(pm4, strlen(pm4));
        (void)qcom_usb_debug_write("\n", 1);
        (void)qcom_usb_debug_wait_drained(300);
        native_gpu_ib_at_report(0x25e50000ull, 0x3F00, raw, sizeof(raw), pm4, sizeof(pm4));
        (void)qcom_usb_debug_write("ELISH IB@5000+3F00: ", 21);
        (void)qcom_usb_debug_write(raw, strlen(raw));
        (void)qcom_usb_debug_write("\n", 1);
        (void)qcom_usb_debug_wait_drained(300);
        (void)qcom_usb_debug_write("ELISH PM4@5000+3F00: ", 22);
        (void)qcom_usb_debug_write(pm4, strlen(pm4));
        (void)qcom_usb_debug_write("\n", 1);
        (void)qcom_usb_debug_wait_drained(300);
        native_gpu_ib_at_report(0x25e50000ull, 0x3F40, raw, sizeof(raw), pm4, sizeof(pm4));
        (void)qcom_usb_debug_write("ELISH IB@5000+3F40: ", 21);
        (void)qcom_usb_debug_write(raw, strlen(raw));
        (void)qcom_usb_debug_write("\n", 1);
        (void)qcom_usb_debug_wait_drained(300);
        (void)qcom_usb_debug_write("ELISH PM4@5000+3F40: ", 22);
        (void)qcom_usb_debug_write(pm4, strlen(pm4));
        (void)qcom_usb_debug_write("\n", 1);
        (void)qcom_usb_debug_wait_drained(300);
        native_gpu_ring_ib_report(raw, sizeof(raw));
        (void)qcom_usb_debug_write("ELISH RINGIB: ", 14);
        (void)qcom_usb_debug_write(raw, strlen(raw));
        (void)qcom_usb_debug_write("\n", 1);
        (void)qcom_usb_debug_wait_drained(300);
    }
}
#endif
/* ARMv8.3 pointer authentication: ID_AA64ISAR1_EL1's APA/API/GPA/GPI fields, for whether an
   arm64e (PAC) userland could run on this SoC at all. */
extern uint32_t cs_text_fixup_parsed __attribute__((weak_import));
extern uint32_t cs_text_fixup_applied __attribute__((weak_import));
extern uint32_t cs_text_fixup_done __attribute__((weak_import));
static void elish_cpu_report(void)
{
    uint64_t isar1;
    char text[128];
    __asm__ volatile("mrs %0, S3_0_C0_C6_1" : "=r"(isar1));
    int length = snprintf(text, sizeof(text), "ELISH CPU: isar1=%016llx apa=%llu api=%llu gpa=%llu gpi=%llu\n",
        (unsigned long long)isar1, (unsigned long long)((isar1 >> 4) & 0xf), (unsigned long long)((isar1 >> 8) & 0xf),
        (unsigned long long)((isar1 >> 24) & 0xf), (unsigned long long)((isar1 >> 28) & 0xf));
    if (length > 0 && (size_t)length < sizeof(text)) {
        (void)qcom_usb_debug_write(text, (size_t)length);
        (void)qcom_usb_debug_wait_drained(300);
    }
    if (&cs_text_fixup_parsed && &cs_text_fixup_applied) {
        length = snprintf(text, sizeof(text), "ELISH FIXUP: parsed=%u applied=%u done=%03x\n",
                          cs_text_fixup_parsed, cs_text_fixup_applied, &cs_text_fixup_done ? cs_text_fixup_done : 0);
        if (length > 0 && (size_t)length < sizeof(text)) {
            (void)qcom_usb_debug_write(text, (size_t)length);
            (void)qcom_usb_debug_wait_drained(300);
        }
    }
}
extern size_t strlen(const char *);
extern int strcmp(const char *, const char *);
extern processor_t thread_bind(processor_t);
extern void thread_terminate_self(void);

#ifdef ELISH_UI_TRACE
#include "UmiUserWire.h"
uint64_t boot_progress_epoch, boot_progress_frequency;
extern void boot_process_capture(void);
extern int umi_ui_wait_snapshot(unsigned first, unsigned seconds, uint64_t rows[8][64]);

static void elish_ui_trace_worker(void *arg, wait_result_t result)
{
    (void)arg;
    (void)result;
    static uint64_t rows[8][64];
    static uint32_t wire[3 + 64 * 42 / sizeof(uint32_t)] = {0x43474244};
    static const unsigned intervals[] = {120, 180, 300};

    __asm__ volatile("isb; mrs %0, cntpct_el0; mrs %1, cntfrq_el0"
        : "=r" (boot_progress_epoch), "=r" (boot_progress_frequency));
    for (unsigned batch = 0; batch < sizeof(intervals) / sizeof(intervals[0]); ++batch) {
        if (assert_wait_timeout((event_t)&boot_progress_epoch, THREAD_UNINT,
                intervals[batch], NSEC_PER_SEC) == THREAD_WAITING)
            thread_block(THREAD_CONTINUE_NULL);

        boot_process_capture();
        uint64_t counter;
        __asm__ volatile("isb; mrs %0, cntpct_el0" : "=r" (counter));
        unsigned seconds = (unsigned)((counter - boot_progress_epoch) / boot_progress_frequency);
        if (!umi_ui_wait_snapshot(batch * 8 + 1, seconds, rows)) continue;
        for (unsigned index = 0; index < 8; ++index) {
            wire[1] = wire[2] = 0;
            if (umi_user_wire_repeat(wire, "WAIT", (unsigned)rows[index][1], rows[index], 64, 1)) {
                (void)qcom_usb_debug_write(wire + 3, wire[2]);
                (void)qcom_usb_debug_wait_drained(200);
            }
        }
    }
    thread_terminate_self();
}
#endif

/* A privileged, write-only sink for the owner log job; off in other boots. */
static int elish_owner_log SYSCTL_HANDLER_ARGS
{
    static const char prefix[] = "ELISH ULOG: ";
    char text[sizeof(prefix) + 768];
    unsigned enabled = 0;
    if (!PE_parse_boot_argn("elish-owner-log", &enabled, sizeof(enabled)) || enabled != 1)
        return ENOENT;
    if (!req->newptr || !req->newlen || req->newlen >= 768)
        return EINVAL;
    memcpy(text, prefix, sizeof(prefix) - 1);
    char *line = text + sizeof(prefix) - 1;
    int error = SYSCTL_IN(req, line, req->newlen);
    if (error) return error;
    for (size_t i = 0; i < req->newlen; ++i) {
        if ((unsigned char)line[i] < ' ' || line[i] == 127) line[i] = ' ';
    }
    line[req->newlen] = '\n';
    size_t size = sizeof(prefix) + req->newlen;
    return qcom_usb_debug_write(text, size) == size ? 0 : EIO;
}
SYSCTL_PROC(_debug, OID_AUTO, elish_owner_log, CTLTYPE_OPAQUE | CTLFLAG_WR | CTLFLAG_LOCKED,
    0, 0, elish_owner_log, "-", "Owner unified-log USB sink");

/* The alternate kernel linker requires definitions for these weak board hooks. */
int boot_reset_bootloader(char *text, unsigned size);
void boot_progress_persist(const char *text, uint32_t color);
volatile uint32_t elish_usb_marker_ready;
volatile uint32_t elish_usb_marker_failed;
char elish_panic_text[2048];
void elish_panic_report(const char *text, size_t length);
static volatile uint32_t *restart_reason;
static unsigned panic_reset_seconds;

static void request_fastboot_reset(void)
{
    if (!restart_reason) return;
    *restart_reason = 0x77665500;
    __asm__ volatile("dsb sy" ::: "memory");
    if (*restart_reason != 0x77665500) return;
    __asm__ volatile("movz w0, #9\nmovk w0, #0x8400, lsl #16\n"
                     "mov x1, xzr\nmov x2, xzr\nmov x3, xzr\ndsb sy\nsmc #0"
                     ::: "x0", "x1", "x2", "x3", "x4", "x5", "x6", "x7",
                         "x8", "x9", "x10", "x11", "x12", "x13", "x14", "x15",
                         "x16", "x17", "memory");
}

void elish_panic_report(const char *text, size_t length)
{
    static const char prefix[] = "\nXNU PANIC: ";
    (void)qcom_usb_debug_enqueue(prefix, sizeof(prefix) - 1);
    (void)qcom_usb_debug_enqueue(text, length);
    qcom_usb_debug_panic_drain();
    if (panic_reset_seconds && panic_reset_seconds <= 3600)
        request_fastboot_reset();
}

static void report(const char *text)
{
    volatile uint32_t *ring = (volatile uint32_t *)ml_io_map(0xb0000000, 0x200000);
    const uint32_t capacity = 0x200000 - 12;
    if (!ring || ring[0] != 0x43474244 || ring[1] >= capacity || ring[2] > capacity) {
        return;
    }
    volatile char *bytes = (volatile char *)(ring + 3);
    uint32_t next = ring[1], size = ring[2];
    for (; *text; ++text) {
        bytes[next] = *text;
        next = next + 1 == capacity ? 0 : next + 1;
        if (size < capacity) ++size;
    }
    __asm__ volatile("dsb sy" ::: "memory");
    ring[1] = next;
    ring[2] = size;
    __asm__ volatile("dsb sy" ::: "memory");
}

void boot_progress_persist(const char *text, uint32_t color)
{
    report(text);
    report("\n");
}

static void elish_cpu_status(volatile const uint32_t *epss, uint64_t boot_ms)
{
    static uint32_t previous[3][3] = {{UINT32_MAX}};
    uint32_t domains[3][3];
    for (unsigned domain = 0; domain < 3; ++domain) {
        // SM8250 vendor DT: three adjacent EPSS pages. Use the T970 read-only register set.
        volatile const uint32_t *regs = epss + domain * (0x1000 / sizeof(*epss));
        domains[domain][0] = regs[0x0 / 4];
        domains[domain][1] = regs[0x20 / 4];
        domains[domain][2] = regs[0x320 / 4];
    }
    if (memcmp(previous, domains, sizeof(domains)) == 0) return;
    memcpy(previous, domains, sizeof(domains));
    char text[128];
    int length = snprintf(text, sizeof(text),
        "ELISH CPU: boot-ms=%llu enable/state/vote=%x/%x/%x %x/%x/%x %x/%x/%x\n",
        (unsigned long long)boot_ms, domains[0][0], domains[0][1], domains[0][2],
        domains[1][0], domains[1][1], domains[1][2], domains[2][0], domains[2][1], domains[2][2]);
    if (length > 0 && (size_t)length < sizeof(text)) {
        (void)qcom_usb_debug_enqueue(text, (size_t)length);
    }
}

static void elish_screenshot_worker(void *arg, wait_result_t result)
{
    (void)arg;
    (void)result;
    processor_t cpu = cpu_to_processor(master_cpu);
    if (cpu) {
        thread_bind(cpu);
        thread_block(THREAD_CONTINUE_NULL);
        if (qcom_usb_debug_control_start()) {
            static const char ready[] = "ELISH SCREENSHOT: USB control ready\n";
            static const unsigned samples[] = {30, 120, 240, 300, 360, 420};
            uint64_t start = mach_absolute_time();
            unsigned sample = 0;
            unsigned cpu_status = 0;
            PE_parse_boot_argn("elish-cpu-status", &cpu_status, sizeof(cpu_status));
            volatile const uint32_t *epss = cpu_status == 1 ?
                (volatile const uint32_t *)ml_io_map(0x18591000, 0x3000) : NULL;
            uint64_t last_cpu_window = 0;
#if ELISH_LEGACY_DISPLAY_TRACE
            unsigned last_frame_sample = 0;
            uint32_t last_accepted = 0, last_retired = 0;
            uint64_t last_completed = 0, last_vsync = 0, last_timeouts = 0;
#endif
            (void)qcom_usb_debug_write(ready, sizeof(ready) - 1);
            while (!panic_active()) {
                qcom_usb_debug_poll();
                /* The host's REBOOT verb only queues a request; the PSCI reset that services it lives here, next to the timer's. */
                if (qcom_usb_debug_control_take_reboot()) request_fastboot_reset();
                if (assert_wait_timeout((event_t)&elish_usb_marker_ready, THREAD_UNINT,
                        1, NSEC_PER_MSEC) == THREAD_WAITING)
                    thread_block(THREAD_CONTINUE_NULL);
                uint64_t now = mach_absolute_time(), elapsed;
                absolutetime_to_nanoseconds(now - start, &elapsed);
                unsigned seconds = (unsigned)(elapsed / NSEC_PER_SEC);
                if (epss) {
                    const uint64_t cpu_window = elapsed / (20 * NSEC_PER_MSEC);
                    if (cpu_window != last_cpu_window) {
                        last_cpu_window = cpu_window;
                        uint64_t uptime;
                        absolutetime_to_nanoseconds(now, &uptime);
                        elish_cpu_status(epss, uptime / NSEC_PER_MSEC);
                    }
                }
#if ELISH_LEGACY_DISPLAY_TRACE
                if (seconds != last_frame_sample) {
                    last_frame_sample = seconds;
                    uint32_t accepted = native_legacy_swap_accepted_count;
                    uint32_t retired = native_legacy_retirement_calls;
                    uint64_t completed = native_gop_gpu_completions;
                    uint64_t vsync = native_legacy_vsync_events[1];
                    uint64_t timeouts = native_legacy_swap_timeouts;
                    if (accepted != last_accepted || retired != last_retired || completed != last_completed ||
                            vsync != last_vsync || timeouts != last_timeouts) {
                        uint64_t uptime;
                        absolutetime_to_nanoseconds(now, &uptime);
                        char frames[208];
                        int length = snprintf(frames, sizeof(frames),
                            "ELISH FRAMES: boot-ms=%llu accepted=%u retired=%u gpu-done=%llu vsync-sent=%llu timeouts=%llu\n",
                            (unsigned long long)(uptime / NSEC_PER_MSEC), accepted, retired,
                            (unsigned long long)completed, (unsigned long long)vsync, (unsigned long long)timeouts);
                        if (length > 0 && (size_t)length < sizeof(frames))
                            (void)qcom_usb_debug_write(frames, (size_t)length);
                        last_accepted = accepted;
                        last_retired = retired;
                        last_completed = completed;
                        last_vsync = vsync;
                        last_timeouts = timeouts;
                    }
                }
#endif
                if (sample < sizeof(samples) / sizeof(samples[0]) && seconds >= samples[sample]) {
                    ++sample;
#if ELISH_DSP_TRACE
                    char dsp[288];
                    int dsp_length = snprintf(dsp, sizeof(dsp),
                        "ELISH DSP: at=%us adsp stage=%d rc=%d slave=%x items=%x qmp=%x slpi stage=%d rc=%d slave=%x items=%x accel=%d axes-mg=%d/%d/%d fw-kib=%d/%d\n",
                        seconds, native_adsp_stats[0], native_adsp_stats[1], (unsigned)native_adsp_stats[3],
                        (unsigned)native_adsp_stats[4], (unsigned)native_adsp_stats[5], t970_sensors[0],
                        t970_sensors[1], (unsigned)t970_sensors[3], (unsigned)t970_sensors[4],
                        t970_accel[0], t970_accel[1], t970_accel[2], t970_accel[3],
                        native_adsp_stats[7], t970_sensors[6]);
                    if (dsp_length > 0 && (size_t)dsp_length < sizeof(dsp))
                        qcom_usb_debug_write(dsp, (size_t)dsp_length);
#endif
#if ELISH_LEGACY_DISPLAY_TRACE
                    char text[512];
                    int length = snprintf(text, sizeof(text),
                        "ELISH SWAP: at=%us accepted=%u rejected=%u retired=%u BGRA=%u &BGA=%u RGhA=%u bad-format=%u last-bad=%08x direct=%u gpu=%u/%u cpu=%u/%u copy-ticks=%llu/%llu gpu-fail=%llu timeout=%llu gpu-done=%llu abandoned=%llu vsync-hz=%u started=%llu armed=%llu idle=%llu sent=%llu late=%llu refresh=%llu\n",
                        seconds, native_legacy_swap_accepted_count, native_legacy_swap_rejected_count,
                        native_legacy_retirement_calls, native_legacy_formats[0], native_legacy_formats[1],
                        native_legacy_formats[2], native_legacy_formats[3], native_legacy_formats[4],
                        native_legacy_formats[5], native_legacy_formats[6], native_legacy_formats[7],
                        native_legacy_formats[8], native_legacy_formats[9],
                        (unsigned long long)native_legacy_copy_sum, (unsigned long long)native_legacy_copy_max,
                        (unsigned long long)native_legacy_early_failures, (unsigned long long)native_legacy_swap_timeouts,
                        (unsigned long long)native_gop_gpu_completions, (unsigned long long)native_gop_gpu_abandoned, native_legacy_vsync_hz,
                        (unsigned long long)native_legacy_vsync_events[4], (unsigned long long)native_legacy_vsync_events[0],
                        (unsigned long long)native_legacy_vsync_events[2], (unsigned long long)native_legacy_vsync_events[1],
                        (unsigned long long)native_legacy_vsync_events[3], (unsigned long long)native_legacy_vsync_events[5]);
                    if (length > 0 && (size_t)length < sizeof(text)) {
                        (void)qcom_usb_debug_write(text, (size_t)length);
                        (void)qcom_usb_debug_wait_drained(300);
                    }
                    length = snprintf(text, sizeof(text),
                        "ELISH WAIT: reasons=%llu,%llu,%llu,%llu stats=%llu,%llu,%llu,%llu,%llu,%llu,%llu complete=%llu/%llu smmu=%u/%u/%u ids=%u,%u n=%u,%u gpu=%u/%u gmu=%u/%u ib-submit=%u ib-reg=%u ib-base=%x w=%08x,%08x,%08x,%08x,%08x,%08x,%08x,%08x\n",
                        (unsigned long long)native_gop_wait_reasons[0], (unsigned long long)native_gop_wait_reasons[1],
                        (unsigned long long)native_gop_wait_reasons[2], (unsigned long long)native_gop_wait_reasons[3],
                        (unsigned long long)native_gop_wait_stats[0], (unsigned long long)native_gop_wait_stats[1],
                        (unsigned long long)native_gop_wait_stats[2], (unsigned long long)native_gop_wait_stats[3],
                        (unsigned long long)native_gop_wait_stats[4], (unsigned long long)native_gop_wait_stats[5],
                        (unsigned long long)native_gop_wait_stats[6], (unsigned long long)native_gop_complete_calls, (unsigned long long)native_gop_complete_errors,
                        arm_smmu_attach_calls, arm_smmu_attach_ok, arm_smmu_attach_fail,
                        arm_smmu_attach_sid[0], arm_smmu_attach_sid[1], arm_smmu_attach_cnt[0], arm_smmu_attach_cnt[1],
                        native_gpu_smmu_attach_calls, native_gpu_smmu_attach_status,
                        native_gmu_smmu_attach_calls, native_gmu_smmu_attach_status,
                        native_adreno_ib_submit_words, native_adreno_ib_reg_value, native_adreno_ib_base_lo,
                        native_adreno_submit_dump[0],native_adreno_submit_dump[1],native_adreno_submit_dump[2],native_adreno_submit_dump[3],
                        native_adreno_submit_dump[4],native_adreno_submit_dump[5],native_adreno_submit_dump[6],native_adreno_submit_dump[7]);
                    if (length > 0 && (size_t)length < sizeof(text)) {
                        (void)qcom_usb_debug_write(text, (size_t)length);
                        (void)qcom_usb_debug_wait_drained(300);
                    }
#endif
#if ELISH_GPU_TRACE
                    elish_gpu_report(seconds);
#endif
                    elish_cpu_report();
                }
            }
        }
        thread_bind(PROCESSOR_NULL);
    }
    thread_terminate_self();
}

/* CDC trace of the offline owner root/exec checkpoints (XNU_ELISH_OWNER_TRACE). */
void elish_owner_stage(const char *stage)
{
    static const char prefix[] = "ELISH OWNER: ";
    if (!stage) return;
    (void)qcom_usb_debug_write(prefix, sizeof(prefix) - 1);
    (void)qcom_usb_debug_write(stage, strlen(stage));
    (void)qcom_usb_debug_write("\n", 1);
    (void)qcom_usb_debug_wait_drained(200);
    if (strcmp(stage, "load_init_program enter") == 0) {
        unsigned enabled = 0;
        thread_t worker = THREAD_NULL;
        if (PE_parse_boot_argn("offline-screenshot", &enabled, sizeof(enabled)) && enabled == 1 &&
            kernel_thread_start(elish_screenshot_worker, NULL, &worker) == KERN_SUCCESS)
            thread_deallocate(worker);
#ifdef ELISH_UI_TRACE
        if (kernel_thread_start(elish_ui_trace_worker, NULL, &worker) == KERN_SUCCESS)
            thread_deallocate(worker);
#endif
#if ELISH_LEGACY_DISPLAY_TRACE
        /* Publish after BSD autoconfiguration and before launchd starts. */
        extern void native_keystore_probe(void);
        native_keystore_probe();
#endif
    }
}

void elish_owner_root_result(int apple, int owner, int readonly, unsigned device)
{
    char text[112];
    int length = snprintf(text, sizeof(text), "ELISH OWNER: root apple=%d owner=%d readonly=%d device=%u\n",
        apple, owner, readonly, device);
    if (length > 0 && (size_t)length < sizeof(text)) {
        (void)qcom_usb_debug_write(text, (size_t)length);
        (void)qcom_usb_debug_wait_drained(200);
    }
}

static volatile unsigned elish_owner_exec_count;

void elish_task_hold_trace(int pid, const char *event, int result, int holds)
{
    static unsigned count;
    if (pid <= 0 || __atomic_fetch_add(&count, 1u, __ATOMIC_RELAXED) >= 4096) return;
    uint64_t uptime;
    absolutetime_to_nanoseconds(mach_absolute_time(), &uptime);
    char text[144];
    int length = snprintf(text, sizeof(text), "ELISH APP: boot-ms=%llu event=%s pid=%d caller=%d rc=%d holds=%d\n",
        (unsigned long long)(uptime / NSEC_PER_MSEC), event, pid, proc_selfpid(), result, holds);
    if (length > 0 && (size_t)length < sizeof(text)) {
        (void)qcom_usb_debug_enqueue(text, (size_t)length);
    }
}

static bool elish_owner_watch_ui(const char *name)
{
    return strcmp(name, "Setup") == 0 || strcmp(name, "PreBoard") == 0 ||
        strcmp(name, "budd") == 0 || strcmp(name, "SpringBoard") == 0 ||
        strcmp(name, "backboardd") == 0 || strcmp(name, "lsd") == 0 ||
        strcmp(name, "com.apple.datami") == 0 || strcmp(name, "datamigrator") == 0;
}

/* Bounded so a busy launchd cannot flood the CDC channel. */
void elish_owner_exec(int pid, const char *name, const char *stage)
{
    char text[128];
    int length;
    if (!stage || !name || strcmp(stage, "exec process signature accepted") != 0) return;
    if (__atomic_fetch_add(&elish_owner_exec_count, 1u, __ATOMIC_RELAXED) >= 2000 &&
        !elish_owner_watch_ui(name)) return;
    uint64_t uptime;
    absolutetime_to_nanoseconds(mach_absolute_time(), &uptime);
    length = snprintf(text, sizeof(text), "ELISH OWNER: exec pid=%d name=%s boot-ms=%llu\n",
        pid, name, (unsigned long long)(uptime / NSEC_PER_MSEC));
    if (length > 0 && (size_t)length < sizeof(text)) {
        /* Keep USB drain latency out of app launch. */
        (void)qcom_usb_debug_enqueue(text, (size_t)length);
    }
}

static volatile unsigned elish_owner_exit_count;
extern unsigned int elish_owner_shared_region_slide(void);
extern int copyinstr(user_addr_t, void *, size_t, size_t *);

void elish_radio_trace(const char *operation, const char *name, const char *detail, int error)
{
    static unsigned samples;
    if (__atomic_fetch_add(&samples, 1u, __ATOMIC_RELAXED) >= 96) return;

    char text[160];
    int length = snprintf(text, sizeof(text), "ELISH RADIO: %s pid=%d name=%s detail=%s err=%d\n",
        operation, proc_selfpid(), name, detail, error);
    if (length > 0 && (size_t)length < sizeof(text)) {
        /* Leave controller polling to the USB worker. */
        (void)qcom_usb_debug_enqueue(text, (size_t)length);
    }
}

/* Observe the failed request after VFS releases the directory vnodes, as in umi. */
void elish_owner_mkdir_error(user_addr_t path_address, int fd, int error)
{
    static unsigned springboard_samples, backboard_samples, lsd_samples;
    unsigned *samples;
    char name[32];
    proc_selfname(name, sizeof(name));
    if (strcmp(name, "SpringBoard") == 0) samples = &springboard_samples;
    else if (strcmp(name, "backboardd") == 0) samples = &backboard_samples;
    else if (strcmp(name, "lsd") == 0) samples = &lsd_samples;
    else return;
    if (__atomic_fetch_add(samples, 1u, __ATOMIC_RELAXED) >= 24) return;

    char path[512], text[640];
    size_t copied;
    int copy_error = copyinstr(path_address, path, sizeof(path), &copied);
    if (copy_error) path[0] = '\0';
    for (size_t i = 0; path[i]; ++i) {
        if ((unsigned char)path[i] < ' ' || path[i] == 127) path[i] = '?';
    }
    int length = snprintf(text, sizeof(text), "ELISH OWNER: mkdir pid=%d name=%s fd=%d err=%d patherr=%d path=%s\n",
        proc_selfpid(), name, fd, error, copy_error, path);
    if (length > 0 && (size_t)length < sizeof(text)) {
        (void)qcom_usb_debug_enqueue(text, (size_t)length);
    }
}

static void elish_owner_fault_stack(int pid, const char *name, const char *reason)
{
    static unsigned lsd_samples, backboard_samples, springboard_samples;
    unsigned *samples;
    if (strcmp(name, "lsd") == 0) samples = &lsd_samples;
    else if (strcmp(name, "backboardd") == 0) samples = &backboard_samples;
    else if (strcmp(name, "SpringBoard") == 0) samples = &springboard_samples;
    else return;
    if (pid != proc_selfpid() || !ml_get_interrupts_enabled()) return;
    if (__atomic_fetch_add(samples, 1u, __ATOMIC_RELAXED) >= 4) return;

    uintptr_t frames[16];
    struct backtrace_user_info info = {0};
    unsigned count = backtrace_user(frames, sizeof(frames) / sizeof(frames[0]), NULL, &info);
    char text[480];
    int length = snprintf(text, sizeof(text), "ELISH OWNER: %s stack pid=%d name=%s slide=0x%x frames=%u err=%d:",
        reason, pid, name, elish_owner_shared_region_slide(), count, info.btui_error);
    for (unsigned i = 0; i < count && length > 0 && length < (int)sizeof(text); ++i) {
        length += snprintf(text + length, sizeof(text) - (size_t)length, " 0x%llx", (unsigned long long)frames[i]);
    }
    if (length > 0 && length < (int)sizeof(text)) {
        text[length++] = '\n';
        (void)qcom_usb_debug_write(text, (size_t)length);
        (void)qcom_usb_debug_wait_drained(200);
    }
}

void elish_owner_exit(int pid, const char *name, int rv, unsigned ns, uint64_t code)
{
    char text[144];
    int length, exited = (rv & 0x7f) == 0, status = exited ? ((rv >> 8) & 0xff) : (rv & 0x7f);
    if (!name) return;
    if (__atomic_fetch_add(&elish_owner_exit_count, 1u, __ATOMIC_RELAXED) >= 200 &&
        !elish_owner_watch_ui(name)) return;
    length = snprintf(text, sizeof(text), "ELISH OWNER: exit pid=%d name=%s %s=%d ns=%u code=0x%llx\n",
        pid, name, exited ? "code" : "sig", status, ns, (unsigned long long)code);
    if (length > 0 && (size_t)length < sizeof(text)) {
        (void)qcom_usb_debug_write(text, (size_t)length);
        (void)qcom_usb_debug_wait_drained(200);
    }
    if (!exited && status == SIGABRT) elish_owner_fault_stack(pid, name, "SIGABRT");
}

static volatile unsigned elish_owner_breakpoint_count, elish_owner_abort_count;

static void elish_owner_user_report(const char *kind, void *state, unsigned esr, unsigned long long fault)
{
    char text[352], name[64];
    proc_t p = current_proc();
    const arm_saved_state_t *saved = state;
    const arm_saved_state64_t *s = saved && !is_saved_state32(saved) ? const_saved_state64(saved) : NULL;
    unsigned long long pc = saved ? (unsigned long long)get_saved_state_pc(saved) : 0;
    unsigned long long lr = saved ? (unsigned long long)get_saved_state_lr(saved) : 0;
    unsigned int slide = elish_owner_shared_region_slide();
    unsigned long long unslid = pc >= slide ? pc - slide : 0;
    unsigned long long lr_unslid = lr >= slide ? lr - slide : 0;
    int length;
    proc_name(p ? proc_getpid(p) : 0, name, sizeof(name));
    length = snprintf(text, sizeof(text), "ELISH OWNER: user %s pid=%d name=%s pc=0x%llx slide=0x%x upc=0x%llx ulr=0x%llx x0=0x%llx x1=0x%llx x2=0x%llx esr=0x%x far=0x%llx\n",
        kind, p ? proc_getpid(p) : 0, name, pc, slide, unslid, lr_unslid,
        s ? (unsigned long long)s->x[0] : 0, s ? (unsigned long long)s->x[1] : 0, s ? (unsigned long long)s->x[2] : 0,
        esr, fault);
    if (length > 0 && (size_t)length < sizeof(text)) {
        (void)qcom_usb_debug_write(text, (size_t)length);
        (void)qcom_usb_debug_wait_drained(200);
    }
    /* CoreImage can branch through a null GL dispatch slot after the Setup transition. */
    if (!pc && !fault && (esr >> 26) == 0x20 && strcmp(name, "SpringBoard") == 0)
        elish_owner_fault_stack(proc_getpid(p), name, "NULL instruction fetch");
}

/* Called from sleh.c for a user breakpoint; a bounded sample, not a hot path. */
void elish_owner_user_breakpoint(void *state, unsigned esr)
{
    if (__atomic_fetch_add(&elish_owner_breakpoint_count, 1u, __ATOMIC_RELAXED) >= 80) return;
    elish_owner_user_report("brk", state, esr, 0);
}

void elish_owner_user_abort(void *state, unsigned esr, uint64_t fault)
{
    if (__atomic_fetch_add(&elish_owner_abort_count, 1u, __ATOMIC_RELAXED) >= 80) return;
    elish_owner_user_report("abort", state, esr, fault);
}

/* The persistent-store hooks are optional for the volatile RAM Data disk. */
int native_ufs_store_write_cached(uint64_t block, uint32_t count, const void *source)
{
    extern int native_ufs_store_write(uint64_t, uint32_t, const void *);
    return native_ufs_store_write(block, count, source);
}

int ml_static_mfree_prepare(vm_offset_t vaddr, vm_size_t size)
{
    (void)vaddr;
    (void)size;
    return 0;
}

int boot_reset_bootloader(char *text, unsigned size)
{
#if ELISH_OWNER_ROOT_TRACE
    char snapshot[1800];
    char name[64] = {0};
    char data[80] = "";
    char display[224] = "";
    char gpu[900] = "";
    if (native_owner_cache_status == 0) proc_name(1, name, sizeof(name));
#if ELISH_OWNER_DATA_TRACE
    snprintf(data, sizeof(data), " Data stage=%d status=%d",
        native_owner_data_stage, native_owner_data_status);
#endif
#if ELISH_LEGACY_DISPLAY_TRACE
    snprintf(display, sizeof(display), " display stage=%u start=%d probe=%u dt=%u reg=%u gop=%ux%u clients=%u swaps=%u/%u transfer=%u/%x bytes=%llu retire=%u",
        native_legacy_stage, native_legacy_start_result, native_legacy_probe_match,
        native_legacy_dt_attached, native_legacy_registration_calls,
        native_legacy_gop_width, native_legacy_gop_height, native_legacy_client_calls,
        native_legacy_swap_accepted_count, native_legacy_swap_rejected_count,
        native_legacy_transfer_calls, (unsigned)native_legacy_transfer_status,
        (unsigned long long)native_legacy_transfer_bytes, native_legacy_retirement_calls);
#endif
#if ELISH_GPU_TRACE
    snprintf(gpu, sizeof(gpu), " gpu chg=%u step=%u addon=%d/%d,%d/%d,%d/%d files=%d w=%d eq=%d x=%d e=%d | %s | %s | %s | %s | %s",
        native_gpu_changes, native_gpu_step,
        native_gpu_addon_stage, native_gpu_addon_status, native_gpu_addon2_stage, native_gpu_addon2_status,
        native_gpu_addon3_stage, native_gpu_addon3_status, native_gpu_addon_files, native_gpu_addon_written,
        native_gpu_addon_same, native_gpu_addon_failed, native_gpu_addon_error,
        native_gpu_rows[0], native_gpu_rows[17], native_gpu_rows[19], native_gpu_rows[24], native_gpu_rows[25]);
#endif
    int length = snprintf(snapshot, sizeof(snapshot),
        "ELISH OWNER: apple=%d accepted=%d readonly=%d SystemOS stage=%d status=%d authorized=%d root_recheck=%d%s%s%s exec=%u pid1=%s\n",
        native_owner_root_apple_autherr, native_owner_root_accepted, native_owner_root_readonly,
        native_owner_cache_stage, native_owner_cache_status, native_owner_cache_authorized,
        native_owner_cache_root_recheck, data, display, gpu, elish_owner_exec_count, name);
    if (length > 0 && (size_t)length < sizeof(snapshot)) {
        qcom_usb_debug_write(snapshot, (size_t)length);
        qcom_usb_debug_wait_drained(1000);
    }
#endif
    report("ELISH USB: requesting bootloader reset\n");
    request_fastboot_reset();
    snprintf(text, size, "bootloader reset did not complete");
    report("ELISH USB: bootloader reset did not complete\n");
    return -1;
}

static void usbSmoke(void)
{
    static const char marker[] = "ELISH XNU USB READY\n";
    struct qcom_usb_debug_status status = {0};
    char text[240];

    /* Map the stock DT restart_reason once, before a panic can hold VM locks. */
    volatile uint32_t *imem = (volatile uint32_t *)ml_io_map(0x146bf000, 0x1000);
    if (imem) restart_reason = imem + 0x65c / sizeof(*imem);
    PE_parse_boot_argn("native-ufs-root-reset", &panic_reset_seconds, sizeof(panic_reset_seconds));
    report("\nELISH USB: starting XNU CDC\n");
    int initialized = qcom_usb_debug_init();
    int drained = initialized && qcom_usb_debug_write(marker, sizeof(marker) - 1) == sizeof(marker) - 1 &&
        qcom_usb_debug_wait_drained(7000);
    if (initialized && drained) {
        __atomic_store_n(&elish_usb_marker_ready, 1u, __ATOMIC_RELEASE);
    } else {
        __atomic_store_n(&elish_usb_marker_failed, 1u, __ATOMIC_RELEASE);
    }
    qcom_usb_debug_peek_status(&status);
    snprintf(text, sizeof(text), "ELISH USB: init=%d drained=%d phase=%u error=%u qualify=%u domain=%u/%u core=%d polls=%u trace=%u/%x/%x\n",
        initialized, drained, status.phase, status.error, status.qcom_result, status.domain_result,
        status.domain_stage, status.core_result, status.poll_calls, status.last_trace, status.trace_a, status.trace_b);
    report(text);
}
STARTUP(KPRINTF, STARTUP_RANK_SECOND, usbSmoke);
