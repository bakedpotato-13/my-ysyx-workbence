
// btn_debouncer.v (宽度/比较已修正，适合 Verilator 警告严谨模式)
// - Synchronize async button into clk domain (2-stage)
// - Debounce by requiring N consecutive stable samples (parameterizable)
// - Output a single-cycle pulse 'pulse' on the pressed edge (released->pressed).
// - Set ACTIVE_LOW=1 for pressed == 0 (default). For active-high button set ACTIVE_LOW=0.

module btn_debouncer #(
    parameter integer CNT_WIDTH = 4,                  // width of counter for debounce interval (small for sim)
    parameter [CNT_WIDTH-1:0] THRESH = 4'd4,          // threshold for debounce (adjust for real hw)
    parameter integer ACTIVE_LOW = 1                  // 1 = pressed is 0, 0 = pressed is 1
)(
    input  wire clk,
    input  wire rstn,    // active-low sync reset
    input  wire btn_in,  // raw async button input
    output reg  btn_sync, // debounced stable level (1 = released, 0 = pressed if ACTIVE_LOW=1)
    output reg  pulse     // single-clock pulse when pressed edge detected
);
    // two-stage synchronizer
    reg [1:0] sync;
    // counter for debounce (width CNT_WIDTH)
    reg [CNT_WIDTH-1:0] cnt;
    reg filtered;

    wire raw = btn_in;

    always @(posedge clk) begin
        if (~rstn) begin
            sync <= 2'b11;
        end else begin
            sync <= {sync[0], raw};
        end
    end

    // filtered holds the stable (synchronized) input after debounce
    // When sync[1] != filtered, start counter; when counter reaches THRESH, accept new state.
    always @(posedge clk) begin
        if (~rstn) begin
            filtered <= 1'b1; // default released
            cnt <= {CNT_WIDTH{1'b0}};
            btn_sync <= 1'b1;
            pulse <= 1'b0;
        end else begin
            pulse <= 1'b0; // default no pulse

            if (sync[1] == filtered) begin
                // stable same as filtered => reset counter
                cnt <= {CNT_WIDTH{1'b0}};
            end else begin
                // changed -> increment counter until threshold
                if (cnt == THRESH) begin
                    // accept new state
                    filtered <= sync[1];
                    cnt <= {CNT_WIDTH{1'b0}};
                    // produce pulse on pressed edge (released->pressed)
                    if (ACTIVE_LOW != 0) begin
                        // pressed when filtered goes from 1->0 (sync[1] == 0)
                        if (sync[1] == 1'b0) pulse <= 1'b1;
                    end else begin
                        // active-high: pressed when sync[1] == 1
                        if (sync[1] == 1'b1) pulse <= 1'b1;
                    end
                end else begin
                    cnt <= cnt + {{CNT_WIDTH-1{1'b0}}, 1'b1};
                end
            end

            btn_sync <= filtered;
        end
    end

endmodule