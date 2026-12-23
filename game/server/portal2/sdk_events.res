"sdk_events"
{
	"client_beginconnect"
	{
		"local"		"1"
		"address"	"string"
		"ip"		"long"
		"port"		"short"
		"source"	"string"
	}
	"client_connected"
	{
		"local"		"1"
		"address"	"string"
		"ip"		"long"
		"port"		"short"
	}
	"player_connect_client"
	{
		"name"		"string"
		"index"		"byte"
		"userid"	"short"
		"networkid"	"string"
		"bot"		"bool"
	}
	"player_connect_full"
	{
		"userid"	"short"
		"index"		"byte"
	}
	"base_player_teleported"
	{
		"entindex"	"short"
	}
	"host_quit"
	{
		"local"		"1"
	}
}
