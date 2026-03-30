// 8-to-3 Priority Encoder (highest-bit priority)
// Inputs:
//  - din[7:0] : data inputs, bit7 has highest priority
//  - en       : enable (when 0, outputs forced to 0 and valid=0)
// Outputs:
//  - dout[2:0]: encoded binary index of highest '1' (7..0)
//  - valid    : 1 if any input is 1 and en==1, else 0
module priority_encoder_8_to_3 (
    input  wire [7:0] din,
    input  wire       en,
    output reg  [2:0] dout,
    output reg        valid
);

always @* begin
    if (!en) begin
        dout  = 3'b000;
        valid = 1'b0;
    end else begin
        // high-priority = din[7]
        if (din[7]) begin dout = 3'b111; valid = 1'b1; end
        else if (din[6]) begin dout = 3'b110; valid = 1'b1; end
        else if (din[5]) begin dout = 3'b101; valid = 1'b1; end
        else if (din[4]) begin dout = 3'b100; valid = 1'b1; end
        else if (din[3]) begin dout = 3'b011; valid = 1'b1; end
        else if (din[2]) begin dout = 3'b010; valid = 1'b1; end
        else if (din[1]) begin dout = 3'b001; valid = 1'b1; end
        else if (din[0]) begin dout = 3'b000; valid = 1'b1; end
        else begin
            dout  = 3'b000;
            valid = 1'b0;
        end
    end
end

endmodule