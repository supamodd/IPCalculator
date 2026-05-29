//IPcalculator
#include<Windows.h>
#include<CommCtrl.h>
#include"resource.h"

/*
----------------------
Prefix:
255.0.0.0 /8
255.255.0.0 /16
255.255.255.0 /24
255.255.255.128	/25
----------------------
*/

BOOL CALLBACK DlgProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
void UpdatePrefixFromMask(HWND hwnd);
void UpdateMaskFromPrefix(HWND hwnd);

INT WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInst, LPSTR lpCmdLine, INT nCmdShow)
{
	DialogBoxParam(hInstance, MAKEINTRESOURCE(IDD_DIALOG_MAIN), NULL, (DLGPROC)DlgProc, NULL);
	return 0;
}

void UpdatePrefixFromMask(HWND hwnd)
{
	if (GetWindowLongPtr(hwnd, GWLP_USERDATA) == 1)
		return;

	HWND hIPmask = GetDlgItem(hwnd, IDC_IPMASK);
	HWND hEditPrefix = GetDlgItem(hwnd, IDC_EDIT_PREFIX);

	DWORD dwIPmask = 0;
	SendMessage(hIPmask, IPM_GETADDRESS, 0, (LPARAM)&dwIPmask);

	int prefix = 0;
	for (int i = 0; i < 32; i++)
	{
		if (dwIPmask & (1 << (31 - i)))
			prefix++;
		else
			break;
	}

	SetWindowLongPtr(hwnd, GWLP_USERDATA, 1);
	SetDlgItemInt(hwnd, IDC_EDIT_PREFIX, prefix, FALSE);
	SetWindowLongPtr(hwnd, GWLP_USERDATA, 0);
}

void UpdateMaskFromPrefix(HWND hwnd)
{
	if (GetWindowLongPtr(hwnd, GWLP_USERDATA) == 1)
		return;

	HWND hIPmask = GetDlgItem(hwnd, IDC_IPMASK);

	int prefix = GetDlgItemInt(hwnd, IDC_EDIT_PREFIX, NULL, FALSE);

	if (prefix < 0) prefix = 0;
	if (prefix > 32) prefix = 32;

	DWORD mask = 0;
	for (int i = 0; i < prefix; i++)
	{
		mask |= (1 << (31 - i));
	}

	BYTE b1 = (mask >> 24) & 0xFF;
	BYTE b2 = (mask >> 16) & 0xFF;
	BYTE b3 = (mask >> 8) & 0xFF;
	BYTE b4 = mask & 0xFF;

	SetWindowLongPtr(hwnd, GWLP_USERDATA, 1);
	SendMessage(hIPmask, IPM_SETADDRESS, 0, MAKEIPADDRESS(b1, b2, b3, b4));
	SetWindowLongPtr(hwnd, GWLP_USERDATA, 0);
}

BOOL CALLBACK DlgProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	switch (uMsg)
	{
	case WM_INITDIALOG:
	{
		SendMessage(GetDlgItem(hwnd, IDC_SPIN_PREFIX), UDM_SETRANGE, 0, MAKEWORD(32, 0));

		SetDlgItemInt(hwnd, IDC_EDIT_PREFIX, 24, FALSE);
		SendMessage(GetDlgItem(hwnd, IDC_IPMASK), IPM_SETADDRESS, 0, MAKEIPADDRESS(255, 255, 255, 0));

		return TRUE;
	}

	case WM_NOTIFY:
	{
		LPNMHDR pnmh = (LPNMHDR)lParam;
		if (pnmh->idFrom == IDC_IPMASK && pnmh->code == IPN_FIELDCHANGED)
		{
			UpdatePrefixFromMask(hwnd);
		}
		return TRUE;
	}

	case WM_COMMAND:
	{
		HWND hIPaddress = GetDlgItem(hwnd, IDC_IPADDRESS);
		HWND hIPmask = GetDlgItem(hwnd, IDC_IPMASK);
		DWORD dwIPaddress = 0;

		switch (LOWORD(wParam))
		{
		case IDC_IPADDRESS:
			if (HIWORD(wParam) == EN_CHANGE)
			{
				SendMessage(hIPaddress, IPM_GETADDRESS, 0, (LPARAM)&dwIPaddress);
				DWORD dwFirst = FIRST_IPADDRESS(dwIPaddress);
				LPARAM lpMask = 0;
				if (dwFirst < 128) lpMask = MAKEIPADDRESS(255, 0, 0, 0);
				else if (dwFirst < 192) lpMask = MAKEIPADDRESS(255, 255, 0, 0);
				else if (dwFirst < 224) lpMask = MAKEIPADDRESS(255, 255, 255, 0);

				// Обновляеем ммаску и сразу префикс
				SendMessage(hIPmask, IPM_SETADDRESS, 0, lpMask);
				UpdatePrefixFromMask(hwnd);
			}
			break;

		case IDC_EDIT_PREFIX:
			if (HIWORD(wParam) == EN_CHANGE)
			{
				UpdateMaskFromPrefix(hwnd);
			}
			break;

		case IDCANCEL:
			EndDialog(hwnd, 0);
			break;
		}
	}
	break;

	case WM_CLOSE:
		EndDialog(hwnd, 0);
		break;
	}
	return FALSE;
}