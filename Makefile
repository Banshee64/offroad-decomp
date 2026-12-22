.PHONY: all clean diff setup split rebuild c-rebuild assets asset-loading asset-geometry vehicle-obj model-lod group-traversal preload-init texture-upload function-index simple-leafs scheduler-calls probe-c probe-c-variants probe-kmc-variants probe-kmc-variants-full probe-kmc-leaf-targets probe-kmc-targets ido-build probe-ido-variants probe-ido53-variants probe-ido71-variants sdk-object-matches sdk-noa9801-object-matches sdk-os20j-object-matches sdk-os20j-symbol-scan verify c-verify template

BASE_ROM := baseroms/offroad.us.z64
SPLIT_DIR := split/offroad.us
BUILT_ROM := $(SPLIT_DIR)/offroad.us.z64
C_BUILT_ROM := $(SPLIT_DIR)/offroad.us.c.z64

all: rebuild

# Fresh clone: split the ROM, index its functions and write stand-ins from
# the ROM for the assembly the repository leaves out.
setup: split function-index
	python3 scripts/generate_local_sources.py

split:
	scripts/split_rom.sh $(BASE_ROM) configs/offroad.us.yaml $(SPLIT_DIR)
	scripts/fix_offroad_split_output.sh $(SPLIT_DIR)

rebuild:
	$(MAKE) -C $(SPLIT_DIR) all

c-rebuild:
	$(MAKE) -C $(SPLIT_DIR) all-c

clean:
	$(MAKE) -C $(SPLIT_DIR) clean

diff: rebuild
	cmp -l $(BASE_ROM) $(BUILT_ROM) | head

verify: rebuild
	scripts/check_match.sh $(BASE_ROM) $(BUILT_ROM)
	scripts/verify_no_culling_patch_sites.py $(BASE_ROM) > notes/offroad.us.no_culling_patch_sites.tsv

c-verify: c-rebuild
	python3 scripts/audit_compiler_pools.py
	python3 scripts/verify_fx_constructor_data.py
	scripts/check_match.sh $(BASE_ROM) $(C_BUILT_ROM)

assets:
	scripts/dump_asset_table.py $(BASE_ROM) > notes/offroad.us.asset_table.tsv
	scripts/extract_asset_table_entries.py $(BASE_ROM) assets/offroad.us

asset-loading:
	python3 scripts/analyze_asset_loading.py $(BASE_ROM) --tsv notes/cmatch/asset_loading_20260906.tsv --selectors-tsv notes/cmatch/asset_selectors_20260906.tsv --json notes/cmatch/asset_loading_20260906.json

asset-geometry:
	python3 scripts/analyze_geometry_asset_prefixes.py $(BASE_ROM) --json notes/cmatch/geometry_asset_prefixes_20260906.json
	python3 scripts/validate_vehicle_asset_layout.py $(BASE_ROM) --json notes/cmatch/vehicle_asset_layout_20260906.json

vehicle-obj:
	python3 scripts/export_vehicle_lod2_obj.py $(BASE_ROM) assets/vehicle_examples

model-lod:
	tools/venv-unicorn/bin/python scripts/test_model_lod_selector.py

group-traversal:
	tools/venv-unicorn/bin/python scripts/test_group_traversal_mips.py

preload-init:
	python3 scripts/asm_diff.py func_800175C0 --end-function func_8001775C --check
	tools/venv-unicorn/bin/python scripts/test_preload_initializer_mips.py --report /tmp/offroad-preload-initializer.json

texture-upload:
	python3 scripts/asm_diff.py func_80016FC8
	python3 scripts/asm_diff.py func_800171B0
	tools/venv-unicorn/bin/python scripts/test_texture_upload_mips.py --report /tmp/offroad-texture-upload.json

.PHONY: transform-pipeline
.PHONY: group-renderer
group-renderer:
	python3 scripts/asm_diff.py func_8001364C --end-function func_80013908
	tools/venv-unicorn/bin/python scripts/test_group_renderer_mips.py

.PHONY: wheel-renderer
wheel-renderer:
	python3 scripts/asm_diff.py func_80013908 --end-function func_80013AC8 --check
	tools/venv-unicorn/bin/python scripts/test_wheel_renderer_mips.py

.PHONY: pending-renderer
pending-renderer:
	python3 scripts/asm_diff.py func_80013C70 --check
	tools/venv-unicorn/bin/python scripts/test_pending_renderer_mips.py

.PHONY: plane-renderer
plane-renderer:
	python3 scripts/asm_diff.py func_80013AC8
	tools/venv-unicorn/bin/python scripts/test_plane_renderer_mips.py

.PHONY: basis-builder compact-basis integer-orientation
.PHONY: phase-lookup
.PHONY: orientation-pipeline
orientation-pipeline:
	python3 scripts/asm_diff.py func_800422D8 --check
	python3 scripts/asm_diff.py func_8004239C --check
	python3 scripts/asm_diff.py func_80042A80 --check
	tools/venv-unicorn/bin/python scripts/test_orientation_pipeline_mips.py

phase-lookup:
	python3 scripts/asm_diff.py func_8004239C --check
	tools/venv-unicorn/bin/python scripts/test_phase_lookup_mips.py

basis-builder:
	python3 scripts/asm_diff.py func_80042A80 --check
	tools/venv-unicorn/bin/python scripts/test_basis_builder_mips.py

compact-basis:
	python3 scripts/asm_diff.py func_800433A4 --check
	tools/venv-unicorn/bin/python scripts/test_compact_basis_mips.py

integer-orientation:
	python3 scripts/asm_diff.py func_800434E0 --check
	tools/venv-unicorn/bin/python scripts/test_integer_orientation_mips.py

.PHONY: indexed-projector
indexed-projector:
	python3 scripts/asm_diff.py func_80013450 --check
	tools/venv-unicorn/bin/python scripts/test_indexed_projection_mips.py

transform-pipeline:
	python3 scripts/asm_diff.py func_80013238 --check
	python3 scripts/asm_diff.py func_80013260 --check
	python3 scripts/asm_diff.py func_8001328C
	python3 scripts/asm_diff.py func_80017370 --check
	tools/venv-unicorn/bin/python scripts/test_transform_pipeline_mips.py --report /tmp/offroad-transform-pipeline.json

function-index:
	mkdir -p notes
	scripts/index_asm_functions.py $(SPLIT_DIR)/offroad.us.s --function-starts configs/offroad.us.function_starts.tsv --ignore-labels configs/offroad.us.function_label_ignores.txt > notes/offroad.us.functions.tsv

simple-leafs:
	scripts/find_simple_leafs.py $(SPLIT_DIR)/offroad.us.s > notes/offroad.us.simple_leafs.tsv

scheduler-calls: function-index
	scripts/analyze_scheduler_calls.py > notes/scheduler_callsite_report.tsv

probe-c:
	scripts/probe_c_compiler.sh

probe-c-variants:
	scripts/probe_c_variants.py

probe-kmc-variants:
	scripts/probe_kmc_variants.py

probe-kmc-variants-full:
	scripts/probe_kmc_variants.py --full

probe-kmc-leaf-targets:
	scripts/probe_kmc_leaf_targets.py

probe-kmc-targets:
	scripts/probe_kmc_targets.py

ido-build:
	$(MAKE) -C third_party/ido-static-recomp setup
	$(MAKE) -C third_party/ido-static-recomp VERSION=5.3 -j4
	$(MAKE) -C third_party/ido-static-recomp VERSION=7.1 -j4

probe-ido-variants:
	scripts/probe_ido_variants.py

probe-ido53-variants:
	scripts/probe_ido_variants.py --version 5.3

probe-ido71-variants:
	scripts/probe_ido_variants.py --version 7.1

sdk-object-matches:
	scripts/verify_sdk_object_matches.py $(BASE_ROM) sdk/os20i/extracted-20260903-1/usr/lib/libultra_rom.a notes/sdk/os20i-libultra_rom-labels.tsv notes/sdk/os20i-libultra_rom-object-matches.tsv

sdk-noa9801-object-matches:
	mkdir -p sdk/noa9801/objects sdk/noa9801/patched-libs
	tar -xf sdk/noa9801/extracted-ultra-20260904-1/tmp64/__64ospatches/ultra/object.tar -C sdk/noa9801/objects
	cp sdk/os20i/extracted-20260903-1/usr/lib/libultra_rom.a sdk/noa9801/patched-libs/libultra_rom.a
	mips64-elf-ar rv sdk/noa9801/patched-libs/libultra_rom.a sdk/noa9801/objects/libultra_rom/*.o >/dev/null
	scripts/verify_sdk_object_matches.py $(BASE_ROM) sdk/noa9801/patched-libs/libultra_rom.a notes/sdk/os20i-libultra_rom-labels.tsv notes/sdk/noa9801-libultra_rom-object-matches.tsv --workdir build/noa9801-sdk-object-matches

sdk-os20j-symbol-scan:
	tools/bin/n64sym $(BASE_ROM) -l sdk/os20j/installshield-20260904-1/Ultra_Dev_Base/usr/lib/libgultra_rom.a -f n64split -h 0x7ffff400 -o ghidra/offroad.us.os20j-libgultra_rom.h7ffff400.n64split.yaml

sdk-os20j-object-matches:
	scripts/verify_sdk_object_matches.py $(BASE_ROM) sdk/os20j/installshield-20260904-1/Ultra_Dev_Base/usr/lib/libgultra_rom.a notes/sdk/os20i-libultra_rom-labels.tsv notes/sdk/os20j-libgultra_rom-object-matches.tsv --workdir build/os20j-sdk-object-matches

template:
	scripts/package_template.sh

.PHONY: corner-packet
corner-packet:
	python scripts/asm_diff.py func_800436F8 --check
	tools/venv-unicorn/bin/python scripts/test_corner_packet_mips.py

.PHONY: projection-state-setter
projection-state-setter:
	python scripts/asm_diff.py func_80043C08 --check
	tools/venv-unicorn/bin/python scripts/test_projection_state_setter_mips.py

.PHONY: four-corner-projection
four-corner-projection:
	python scripts/asm_diff.py func_80043784 --check
	python scripts/test_four_corner_projection_host.py

.PHONY: pool-chain
pool-chain:
	python scripts/asm_diff.py func_80044410 --check
	python scripts/test_pool_chain_host.py

.PHONY: ring-sampler
ring-sampler:
	python scripts/asm_diff.py func_80046738 --check
	python scripts/test_ring_sampler_host.py

.PHONY: ring-sampler-second
ring-sampler-second:
	python scripts/asm_diff.py func_80046888 --check
	python scripts/test_ring_sampler_second_host.py

.PHONY: runtime-flags-reset
runtime-flags-reset:
	python scripts/asm_diff.py func_80046D4C --check
	python scripts/test_runtime_flags_reset_host.py

.PHONY: runtime-slots
runtime-slots:
	python scripts/asm_diff.py func_80046E3C --check
	python scripts/test_runtime_slots_host.py

.PHONY: runtime-parameter-step
runtime-parameter-step:
	python scripts/asm_diff.py func_80047104 --check
	python scripts/test_runtime_parameter_step_host.py

.PHONY: runtime-parameter-decrement
runtime-parameter-decrement:
	python scripts/asm_diff.py func_8004714C --check
	python scripts/test_runtime_parameter_decrement_host.py

.PHONY: runtime-parameter-default
runtime-parameter-default:
	python scripts/asm_diff.py func_80046EB0 --check
	python scripts/test_runtime_parameter_default_host.py

.PHONY: runtime-dispatch
runtime-dispatch:
	python scripts/asm_diff.py func_800473C4 --check
	python scripts/test_runtime_dispatch_host.py

.PHONY: runtime-mode-dispatch
runtime-mode-dispatch:
	python scripts/asm_diff.py func_80047410 --check
	python scripts/test_runtime_mode_dispatch_host.py

.PHONY: allocation-finalizer
allocation-finalizer:
	python scripts/asm_diff.py func_8005C3A0 --check
	python scripts/test_allocation_finalizer_host.py

.PHONY: two-word-wrapper
two-word-wrapper:
	python scripts/asm_diff.py func_8005E4E0 --check
	python scripts/test_two_word_wrapper_host.py

.PHONY: vi-event
vi-event:
	python scripts/asm_diff.py func_8005DEA0 --check
	python scripts/test_vi_event_host.py

.PHONY: vi-mode
vi-mode:
	python scripts/asm_diff.py func_8005DF00 --check
	python scripts/test_vi_mode_host.py

.PHONY: vi-swap-buffer
vi-swap-buffer:
	python scripts/asm_diff.py func_8005E0C0 --check
	python scripts/test_vi_swap_buffer_host.py

.PHONY: vi-current-framebuffer
vi-current-framebuffer:
	python scripts/asm_diff.py func_8005DB30 --check
	python scripts/test_vi_current_framebuffer_host.py

.PHONY: sp-task-yielded
sp-task-yielded:
	python scripts/asm_diff.py func_8005DAE0 --check
	python scripts/test_sp_task_yielded_host.py

.PHONY: audio-pan
audio-pan:
	python scripts/asm_diff.py func_8005D050 --check
	python scripts/test_audio_pan_host.py

.PHONY: controller-query
controller-query:
	python scripts/asm_diff.py func_8005E460 --check
	python scripts/test_controller_query_host.py

.PHONY: controller-read
controller-read:
	python scripts/asm_diff.py func_8005E5B0 --check
	python scripts/test_controller_read_host.py

.PHONY: controller-start-read
controller-start-read:
	python scripts/asm_diff.py func_8005E500 --check
	python scripts/test_controller_start_read_host.py

.PHONY: controller-init-data
controller-init-data:
	python scripts/asm_diff.py func_8005E8E0 --check
	python scripts/test_controller_init_data_host.py

.PHONY: controller-request-pack
controller-request-pack:
	python scripts/asm_diff.py func_8005E994 --check
	python scripts/test_controller_request_pack_host.py

.PHONY: controller-init
controller-init:
	python scripts/asm_diff.py func_8005E710 --end-function func_8005E8E0 --check
	python scripts/test_controller_init_host.py

.PHONY: controller-set-channels
controller-set-channels:
	python scripts/asm_diff.py func_8005EA50 --end-function func_8005EAB0 --check
	python scripts/test_controller_set_channels_host.py

.PHONY: cosine-wrapper
cosine-wrapper:
	python scripts/asm_diff.py func_8004212C --check
	python scripts/test_cosine_wrapper_host.py

.PHONY: context-scan-stride
context-scan-stride:
	python scripts/asm_diff.py func_8004046C --check
	python scripts/test_context_scan_stride_host.py

.PHONY: context-scan-stride-alternate
context-scan-stride-alternate:
	python scripts/asm_diff.py func_80040498 --check
	python scripts/test_context_scan_stride_alternate_host.py

.PHONY: state-transition-clear
state-transition-clear:
	python scripts/asm_diff.py func_800573A4 --end-address 0x800573B0 --check
	python scripts/test_state_transition_clear_host.py

.PHONY: vi-black
vi-black:
	python3 scripts/asm_diff.py func_8005E400 --check
	python3 scripts/test_vi_black_host.py

.PHONY: sqrtf-leaf
sqrtf-leaf:
	python3 tools/ngcc/score.py src/libultra/gu/sqrtf.s

.PHONY: os-get-count
os-get-count:
	python3 tools/ngcc/score.py src/libultra/os/getcount.s

.PHONY: os-set-compare
os-set-compare:
	python3 tools/ngcc/score.py src/libultra/os/setcompare.s

.PHONY: os-set-fpc-csr
os-set-fpc-csr:
	python3 tools/ngcc/score.py src/libultra/os/setfpccsr.s

.PHONY: os-get-sr
os-get-sr:
	python3 tools/ngcc/score.py src/libultra/os/getsr.s

.PHONY: al-heap-check
al-heap-check:
	python3 scripts/asm_diff.py func_800571DC --check
	python3 scripts/test_al_heap_check_host.py

.PHONY: time-to-samples-no-round
time-to-samples-no-round:
	python3 scripts/asm_diff.py func_8005C964 --check
	python3 scripts/test_time_to_samples_no_round_host.py

.PHONY: time-to-samples
time-to-samples:
	python3 scripts/asm_diff.py func_8005C9AC --check
	python3 scripts/test_time_to_samples_host.py

.PHONY: next-sample-time
next-sample-time:
	python3 scripts/asm_diff.py func_8005C9F8 --check
	python3 scripts/test_next_sample_time_host.py

.PHONY: syn-add-player
syn-add-player:
	python3 scripts/asm_diff.py func_8005CAB0 --check
	python3 scripts/test_syn_add_player_host.py

.PHONY: collect-pvoices
collect-pvoices:
	python3 scripts/asm_diff.py func_8005C8D0 --check
	python3 scripts/test_collect_pvoices_host.py

.PHONY: free-pvoice
free-pvoice:
	python3 scripts/asm_diff.py func_8005C924 --check
	python3 scripts/test_free_pvoice_host.py

.PHONY: alloc-param
alloc-param:
	python3 scripts/asm_diff.py func_8005C88C --check
	python3 scripts/test_alloc_param_host.py

.PHONY: syn-free-voice
syn-free-voice:
	python3 scripts/asm_diff.py func_8005CB00 --end-function func_8005CBA0 --check
	python3 scripts/test_syn_free_voice_host.py

.PHONY: syn-alloc-voice
syn-alloc-voice:
	python3 scripts/asm_diff.py func_8005CBA0 --end-function func_8005CCC8 --check
	python3 scripts/test_syn_alloc_voice_host.py

.PHONY: allocate-pvoice
allocate-pvoice:
	python3 scripts/asm_diff.py func_8005CCC8 --end-function func_8005CD80 --check
	python3 scripts/test_allocate_pvoice_host.py

.PHONY: syn-stop-voice
syn-stop-voice:
	python3 scripts/asm_diff.py func_8005CD80 --end-function func_8005CE00 --check
	python3 scripts/test_syn_stop_voice_host.py

.PHONY: syn-set-pitch
syn-set-pitch:
	python3 scripts/asm_diff.py func_8005CF00 --end-function func_8005CF90 --check
	python3 scripts/test_syn_set_pitch_host.py

.PHONY: syn-start-voice-params
syn-start-voice-params:
	python3 scripts/asm_diff.py func_8005CE00 --check
	python3 scripts/test_syn_start_voice_params_host.py

.PHONY: syn-alloc-fx
.PHONY: audio-lifecycle
.PHONY: sp-task-control
sp-task-control:
	python3 scripts/asm_diff.py func_8005DA8C --check
	python3 scripts/asm_diff.py func_80066140 --end-function func_80066170 --check
	python3 scripts/test_sp_task_control_host.py

audio-lifecycle:
	python3 scripts/asm_diff.py func_8005C2D0 --check
	python3 scripts/asm_diff.py func_8005C2FC --check
	python3 scripts/test_audio_lifecycle_host.py

syn-alloc-fx:
	python3 scripts/asm_diff.py func_8005D0F0 --check
	python3 scripts/test_syn_alloc_fx_host.py

.PHONY: vi-special-features
vi-special-features:
	python scripts/asm_diff.py func_8005DF50 --check
	python scripts/test_vi_special_features_host.py

.PHONY: matrix-conversions
matrix-conversions:
	python3 scripts/asm_diff.py func_8005D420 --check
	python3 scripts/asm_diff.py func_8005D5B0 --check
	python3 scripts/test_matrix_conversions_host.py

.PHONY: frustum-matrices
frustum-matrices:
	python3 scripts/asm_diff.py func_8005D1A0 --check
	python3 scripts/test_frustum_matrices_host.py

.PHONY: synth-driver
synth-driver:
	python3 scripts/asm_diff.py func_8005C410 --end-function func_8005C6DC --check
	python3 scripts/asm_diff.py func_8005C6DC --end-function func_8005C88C --check
	python3 scripts/test_synth_driver_host.py

.PHONY: ai-and-sp-task-load
ai-and-sp-task-load:
	python3 scripts/asm_diff.py func_8005D6B0 --end-function func_8005D7E0 --check
	python3 scripts/asm_diff.py func_8005D7E0 --end-function func_8005D880 --check
	python3 scripts/asm_diff.py func_8005D880 --check
	python3 scripts/test_ai_and_sp_task_load_host.py

.PHONY: vi-manager
vi-manager:
	python3 scripts/asm_diff.py func_8005DB70 --end-function func_8005DD08 --check
	python3 scripts/asm_diff.py func_8005DD08 --end-function func_8005DEA0 --check
	python3 scripts/test_vi_manager_host.py

.PHONY: controller-pack-and-leo-resume
controller-pack-and-leo-resume:
	python3 scripts/asm_diff.py func_8005E64C --check
	python3 scripts/asm_diff.py func_8006974C --check
	python3 scripts/test_controller_pack_and_leo_resume_host.py

.PHONY: sdk-core-helpers
sdk-core-helpers:
	python3 scripts/asm_diff.py func_80061830 --check
	python3 scripts/asm_diff.py func_800618A0 --check
	python3 scripts/asm_diff.py func_800619E8 --check
	python3 scripts/asm_diff.py func_80061A90 --check
	python3 scripts/asm_diff.py func_8006967C --check
	python3 scripts/asm_diff.py func_80066170 --end-function func_80066270 --check
	python3 scripts/asm_diff.py func_80069080 --end-function func_80069150 --check

.PHONY: vi-swap-context
vi-swap-context:
	python3 scripts/asm_diff.py func_8005E110 --end-function func_8005E400 --check
	python3 scripts/test_vi_swap_context_host.py
