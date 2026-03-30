
// lfsr_top.v (修正版)
// - 内部做同步 + 去抖（single-block）
// - 支持按键极性参数 ACTIVE_HIGH (0 = active-low, 1 = active-high)
// - 使用 LFSR 反馈 x8 = x4 ^ x3 ^ x2 ^ x0 (feedback = lfsr[0]^lfsr[2]^lfsr[3]^lfsr[4])
// - 在确认从 released -> pressed 时推进 LFSR（一次按下推进一次）
// - 输出 seg0 (left) = high nibble, seg1 (right) = low nibble, led = LFSR

module lfsr_top #(
    parameter integer CNT_WIDTH = 8,
    parameter [CNT_WIDTH-1:0] THRESH = 8'd6, // debounce threshold (仿真可减小)
    parameter integer ACTIVE_HIGH = 0        // 0 = pressed is 0 (active-low), 1 = pressed is 1 (active-high)
)(
    input  wire        clk,
    input  wire        rstn,   // active-low reset
    input  wire        btn_raw,// raw external button
    output reg  [6:0]  seg0,
    output reg  [6:0]  seg1,
    output reg  [6:0]  seg2,
    output reg  [6:0]  seg3,
    output reg  [6:0]  seg4,
    output reg  [6:0]  seg5,
    output reg  [6:0]  seg6,
    output reg  [6:0]  seg7,
    output reg  [7:0]  led,

    // debug outputs
    output wire        btn_sync_out,
    output wire        step_pulse_out,
    output wire        raw_edge_out
);

    // Two-stage sync + filtered debounced level
    reg sync0, sync1;
    reg [CNT_WIDTH-1:0] cnt;
    reg filtered; // debounced stable level (logical level after polarity handling)

    // raw edge (before polarity handling) for debug
    reg prev_raw;
    assign raw_edge_out = (prev_raw == 1'b1) && (btn_raw == 1'b0);

    // step pulse debug (one-cycle when we step LFSR)
    reg step_pulse_reg;
    assign step_pulse_out = step_pulse_reg;
    assign btn_sync_out = filtered;

    // LFSR
    reg [7:0] lfsr;
    // feedback per spec: x8 = x4 ^ x3 ^ x2 ^ x0
    wire feedback = lfsr[0] ^ lfsr[2] ^ lfsr[3] ^ lfsr[4];

    // interpret pressed_level depending on ACTIVE_HIGH
    wire pressed_level = (ACTIVE_HIGH != 0) ? 1'b1 : 1'b0;

    // main sequential: sync, debounce, when accepting new state check pressed transition and step LFSR
    always @(posedge clk) begin
        if (~rstn) begin
            sync0 <= 1'b1;
            sync1 <= 1'b1;
            prev_raw <= 1'b1;
            cnt <= {CNT_WIDTH{1'b0}};
            filtered <= 1'b1;
            step_pulse_reg <= 1'b0;
            lfsr <= 8'h01;
        end else begin
            // sync raw
            sync0 <= btn_raw;
            sync1 <= sync0;
            prev_raw <= btn_raw;

            // default clear step pulse
            step_pulse_reg <= 1'b0;

            // compute logical current level after polarity: we handle polarity by comparing to pressed_level later
            // debounce: compare sync1 with filtered; if equal -> stable, else increment counter until THRESH
            if (sync1 == filtered) begin
                cnt <= {CNT_WIDTH{1'b0}};
            end else begin
                if (cnt == THRESH - 1) begin
                    // about to accept new state (sync1)
                    // detect transition released->pressed in logical sense:
                    // released == (not pressed_level), pressed == pressed_level
                    // 判断当前状态！=新状态，且新状态为
                    if ((filtered != pressed_level) && (sync1 == pressed_level)) begin
                        // step LFSR now (atomic here)
                        lfsr <= {feedback, lfsr[7:1]}; // right shift insert feedback at MSB
                        if ({feedback, lfsr[7:1]} == 8'h00) lfsr <= 8'h01;
                        step_pulse_reg <= 1'b1;
                    end
                    filtered <= sync1;
                    cnt <= {CNT_WIDTH{1'b0}};
                end else begin
                    cnt <= cnt + {{CNT_WIDTH-1{1'b0}}, 1'b1};
                end
            end
        end
    end

    // leds show LFSR
    always @(posedge clk) begin
        if (~rstn) led <= 8'h00;
        else led <= lfsr;
    end

    // 7-seg mapping
    function [6:0] nibble_to_seg;
        input [3:0] nib;
        begin
            case (nib)
                4'h0: nibble_to_seg = 7'b0000001;
                4'h1: nibble_to_seg = 7'b1001111;
                4'h2: nibble_to_seg = 7'b0010010;
                4'h3: nibble_to_seg = 7'b0000110;
                4'h4: nibble_to_seg = 7'b1001100;
                4'h5: nibble_to_seg = 7'b0100100;
                4'h6: nibble_to_seg = 7'b0100000;
                4'h7: nibble_to_seg = 7'b0001111;
                4'h8: nibble_to_seg = 7'b0000000;
                4'h9: nibble_to_seg = 7'b0001100;
                4'hA: nibble_to_seg = 7'b0001000;
                4'hB: nibble_to_seg = 7'b1100000;
                4'hC: nibble_to_seg = 7'b0110001;
                4'hD: nibble_to_seg = 7'b1000010;
                4'hE: nibble_to_seg = 7'b0110000;
                4'hF: nibble_to_seg = 7'b0111000;
                default: nibble_to_seg = 7'b1111111;
            endcase
        end
    endfunction

    always @(posedge clk) begin
        if (~rstn) begin
            seg0 <= 7'b1111111; seg1 <= 7'b1111111;
            seg2 <= 7'b1111111; seg3 <= 7'b1111111; seg4 <= 7'b1111111;
            seg5 <= 7'b1111111; seg6 <= 7'b1111111; seg7 <= 7'b1111111;
        end else begin
            seg0 <= nibble_to_seg(lfsr[7:4]);
            seg1 <= nibble_to_seg(lfsr[3:0]);
            seg2 <= 7'b1111111; seg3 <= 7'b1111111; seg4 <= 7'b1111111;
            seg5 <= 7'b1111111; seg6 <= 7'b1111111; seg7 <= 7'b1111111;
        end
    end

endmodule