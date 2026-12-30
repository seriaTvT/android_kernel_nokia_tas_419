/* TAS PVT recovery experiment. These addresses match the stock ramoops
 * console: 0xacb00000 + 2 MiB - 256 KiB - 4 KiB ftrace - 4 KiB pmsg.
 */
#ifdef CONFIG_FIH_TAISHAN
#define TAS_TRACE_CONSOLE	0xaccbe000
#define TAS_TRACE_SIGNATURE	0x43474244
#define TAS_TRACE_WORD		0x34534154	/* "TAS4" */
#define TAS_TRACE_SUFFIX	0x003a3931	/* "19:" plus stage */
#define TAS_TRACE_LENGTH	9		/* "TAS419:0\n" */
#endif
