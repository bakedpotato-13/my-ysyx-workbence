// 7-segment decoder for decimal 0..9 (we only need 0..7 here).
// Input: 4-bit binary value (0..9)
// Output: 7-bit segments [6:0] representing {a,b,c,d,e,f,g}
// NOTE: This implementation outputs active LOW segments for a common-anode display.
// If your board's 7-seg is common-cathode (active HIGH segments), invert the outputs.
// Example:
//   segments = hex7seg(4'd3); // segments to display '3'
module hex7seg (
    input  wire [3:0] value,
    output reg  [6:0] seg  // a b c d e f g 
);
always @* begin
    case (value)
        4'd0: seg = 7'b1000000; // 0
        4'd1: seg = 7'b1111001; // 1
        4'd2: seg = 7'b0100100; // 2
        4'd3: seg = 7'b0110000; // 3
        4'd4: seg = 7'b0011001; // 4
        4'd5: seg = 7'b0010010; // 5
        4'd6: seg = 7'b0000010; // 6
        4'd7: seg = 7'b1111000; // 7
        4'd8: seg = 7'b0000000; // 8
        4'd9: seg = 7'b0000100; // 9
        default: seg = 7'b1111111; // blank (all off for common-anode)
    endcase
end

endmodule